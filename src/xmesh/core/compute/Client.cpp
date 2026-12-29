/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file Client.cpp

File Description:
##  Messages received on the loop, taken by the calling thread
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/security/pairing/ClientAuth.hpp"
#include "x/security/pairing/KnownHosts.hpp"
#include "xmesh/core/compute/Client.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/security/tls/Context.hpp"
#include "x/net/http/WebSocket.hpp"
#include "x/net/loop/Loop.hpp"
#include <condition_variable>
#include <algorithm>
#include <charconv>
#include <fstream>
#include <utility>
#include <future>
#include <thread>
#include <chrono>
#include <cctype>
#include <deque>
#include <mutex>

using namespace std::chrono_literals;

static constexpr std::string_view SCHEME = "xmesh://";
static constexpr std::chrono::seconds PATIENCE = 600s; // without going forward, for an upload or a download
static constexpr std::chrono::seconds LONGEST = 30s; // between two attempts
static constexpr std::chrono::seconds SILENCE = 45s; // of a node asked every 15 s: the connection is dead

struct Message {
    bool binary = false;
    std::string data;
};

// Shared with the callbacks of the socket, which may outlive a call
struct Mailbox {
    std::mutex lock;
    std::condition_variable wake;
    std::deque<Message> messages;
    bool closed = false;

    void put(const bool binary, std::string_view data)
    {
        const std::lock_guard guard(this->lock);

        if (binary || !data.empty()) this->messages.push_back({binary, std::string(data)});
        this->wake.notify_all();
    }

    void close(void)
    {
        const std::lock_guard guard(this->lock);

        this->closed = true;
        this->wake.notify_all();
    }

    // nullopt: nothing in this delay. Throws SocketInit: closed and empty
    std::optional<Message> take(const std::chrono::milliseconds delay)
    {
        std::unique_lock guard(this->lock);

        (void)this->wake.wait_for(guard, delay, [this]() {return this->closed || !this->messages.empty();});
        if (this->messages.empty()) {
            if (this->closed) throw utils::exception::ErrorException(utils::exception::InternalCode::SocketInit, "connection closed by the node");
            return std::nullopt;
        }

        Message message = std::move(this->messages.front());

        this->messages.pop_front();
        return message;
    }
};

struct xmesh::compute::Client::Wire {
    x::net::Loop loop;
    x::security::Context context = x::security::Context::client();
    std::shared_ptr<x::net::WebSocket> socket;
    std::shared_ptr<Mailbox> mailbox = std::make_shared<Mailbox>();
};

[[noreturn]] static void refuse(const utils::exception::InternalCode code, const std::string& reason)
{
    throw utils::exception::ErrorException(code, reason);
}

// Lower case hexadecimal, without the ':' of the link
static std::string plain_fingerprint(std::string_view text)
{
    std::string plain;

    for (const char c: text)
        if (std::isxdigit(static_cast<unsigned char>(c)) != 0) plain += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return plain.size() == 64 ? plain : "";
}

_nodiscard std::optional<xmesh::compute::Target> xmesh::compute::parse_target(std::string_view text)
{
    xmesh::compute::Target target;

    if (text.starts_with(SCHEME)) text.remove_prefix(SCHEME.size());

    const std::size_t question = text.find('?');
    std::string_view query = question == std::string_view::npos ? "" : text.substr(question + 1);
    std::string_view address = text.substr(0, question);
    const std::size_t colon = address.rfind(':');

    if (colon != std::string_view::npos) {
        const std::string_view port = address.substr(colon + 1);
        const auto [end, error] = std::from_chars(port.data(), port.data() + port.size(), target.port);

        if (error != std::errc{} || end != port.data() + port.size() || target.port == 0) return std::nullopt;
        address = address.substr(0, colon);
    }
    if (address.empty() || address.find_first_of(" /\\@") != std::string_view::npos) return std::nullopt;
    target.host = address;

    while (!query.empty()) {
        const std::size_t next = query.find('&');
        const std::string_view pair = query.substr(0, next);

        if (pair.starts_with("code=")) target.code = pair.substr(5);
        else if (pair.starts_with("fp=")) {
            target.fingerprint = plain_fingerprint(pair.substr(3));
            if (target.fingerprint.empty()) return std::nullopt; // a damaged pin is never ignored
        }
        query = next == std::string_view::npos ? "" : query.substr(next + 1);
    }
    return target;
}

xmesh::compute::Client::Client(std::filesystem::path knownHosts, std::string name)
: _knownHosts{std::move(knownHosts)}, _name{std::move(name)}
{
    /* Nothing */
}

xmesh::compute::Client::~Client()
{
    this->close_();
}

void xmesh::compute::Client::close_(void)
{
    if (!this->_wire) return;
    if (this->_wire->socket) this->_wire->socket->close();
    this->_wire->loop.stop();
    this->_wire.reset();
}

void xmesh::compute::Client::connect(const xmesh::compute::Target& target)
{
    this->_target = target;
    this->open_();
}

void xmesh::compute::Client::retry_(const std::function<void(void)>& step, const std::chrono::seconds patience,
    const std::stop_token& stop)
{
    std::chrono::seconds delay = 0s;
    std::chrono::steady_clock::time_point failed{};
    bool broken = false;

    this->_moved = std::chrono::steady_clock::now();
    while (!stop.stop_requested()) {
        try {
            if (broken) this->open_();
            broken = false;
            step(); // xstyle: ignore CPP-UNCHECKED-RETURN
            return;
        } catch (const utils::exception::IException& e) {
            if (e.getCode() != utils::exception::InternalCode::SocketInit) throw;
            if (std::chrono::steady_clock::now() - this->_moved > patience) throw;
        }
        broken = true;

        // It went forward since the last failure: the delay starts again
        delay = delay == 0s || this->_moved > failed ? 1s : std::min(delay * 2, LONGEST);
        failed = std::chrono::steady_clock::now();
        if (this->_lost) this->_lost(delay);

        const std::chrono::steady_clock::time_point again = failed + delay;

        while (!stop.stop_requested() && std::chrono::steady_clock::now() < again)
            std::this_thread::sleep_for(100ms);
    }
}

void xmesh::compute::Client::open_(void)
{
    const xmesh::compute::Target& target = *this->_target;
    x::security::KnownHosts hosts(this->_knownHosts);
    const std::string key = x::security::KnownHosts::key(target.host, target.port);
    const std::optional<x::security::KnownHost> known = hosts.find(key);
    const std::string expected = known ? known->fingerprint : target.fingerprint;
    const std::shared_ptr<std::promise<std::shared_ptr<x::net::WebSocket>>> opened
        = std::make_shared<std::promise<std::shared_ptr<x::net::WebSocket>>>();
    std::future<std::shared_ptr<x::net::WebSocket>> socket = opened->get_future();
    x::net::ConnectOptions options;

    if (known && !target.fingerprint.empty() && target.fingerprint != known->fingerprint)
        refuse(utils::exception::InternalCode::InvalidArgument,
            "the certificate of the node changed: check it, then `xmesh devices forget " + key + "`");

    options.host = target.host;
    options.port = target.port;
    options.path = "/link";
    options.userAgent = "xmesh";
    options.limits.message = xmesh::compute::MAX_BODY;
    if (!expected.empty()) options.pin = x::security::from_hex(expected).value_or(x::security::Bytes{});

    this->close_();
    this->_wire = std::make_unique<Wire>();
    this->_wire->loop.start();

    const std::shared_ptr<Mailbox> mailbox = this->_wire->mailbox;

    this->_wire->loop.invoke([this, &options, mailbox, opened]() {
        x::net::connect_websocket(this->_wire->loop, options, this->_wire->context,
            [mailbox, opened](std::shared_ptr<x::net::WebSocket> connected) {
                connected->onText([mailbox](std::string_view data) {mailbox->put(false, data);});
                connected->onBinary([mailbox](std::string_view data) {mailbox->put(true, data);});
                connected->onClose([mailbox]() {mailbox->close();});
                opened->set_value(std::move(connected));
            },
            [opened](const std::string& error) {
                // the exception can't be copied: thrown, then kept
                try {throw utils::exception::ErrorException(utils::exception::InternalCode::SocketInit, error);}
                catch (...) {opened->set_exception(std::current_exception());}
            });
    });
    if (socket.wait_for(options.timeout + 5s) != std::future_status::ready)
        refuse(utils::exception::InternalCode::SocketInit, "no answer from " + key);
    this->_wire->socket = socket.get();

    x::security::Bytes fingerprint;

    this->_wire->loop.invoke([this, &fingerprint]() {
        const std::optional<x::security::Session>& tls = this->_wire->socket->stream().tls();

        if (tls) fingerprint = tls->peerFingerprint();
    });
    if (fingerprint.empty() || (!expected.empty() && x::security::to_hex(fingerprint) != expected))
        refuse(utils::exception::InternalCode::SocketInit, "the certificate of " + key + " is not the pinned one");

    x::security::ClientAuth auth(xmesh::compute::APP, fingerprint);

    this->send_({
        {"t", "hello"},
        {"device", known ? known->device : ""},
        {"name", this->_name},
        {"kind", "tty"},
        {"os", "desktop"},
        {"nonce", x::security::to_hex(auth.nonce())},
    });

    const x::app::Value challenge = this->expect_("challenge");
    // The code of the link admits once: a node that knows this computer is answered with its secret
    const bool remembered = known && !known->secret.empty() && challenge.value("known", false);
    std::optional<x::app::Value> answer = auth.answer(challenge, remembered ? "" : target.code, known ? known->secret : "", true);

    if (!answer) refuse(utils::exception::InternalCode::InvalidArgument, "a pairing code is needed: --code or the link of the node");
    (*answer)["t"] = "auth";
    this->send_(*answer);

    // A person may have to accept on the node
    const x::app::Value welcome = this->expect_("welcome", 180s);

    if (!auth.verify(welcome))
        refuse(utils::exception::InternalCode::SocketInit, "the node did not prove it knows the code: refused");
    this->_host = welcome.value("host", target.host);

    x::security::KnownHost host;
    const x::app::Value device = welcome.value("device", x::app::Value::object());

    host.name = this->_host;
    host.fingerprint = x::security::to_hex(fingerprint);
    host.device = device.value("id", "");
    host.secret = device.value("secret", "");
    host.last = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    hosts.remember(key, host);
}

void xmesh::compute::Client::send_(const x::app::Value& message) // xstyle: ignore CPP-SINGLE-STATEMENT (_wire is incomplete in the header)
{
    this->_wire->socket->sendText(message.dump());
}

_nodiscard x::app::Value xmesh::compute::Client::expect_(std::string_view type, const std::chrono::seconds timeout)
{
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + timeout;

    while (std::chrono::steady_clock::now() < end) {
        const std::optional<Message> message = this->_wire->mailbox->take(200ms);

        if (!message || message->binary) continue;

        const x::app::Value value = x::app::Value::parse(message->data, nullptr, false);

        if (!value.is_object()) refuse(utils::exception::InternalCode::SocketInit, "malformed message from the node");

        const std::string received = value.value("t", "");

        if (received == "error")
            refuse(utils::exception::InternalCode::InvalidArgument, value.value("message", "refused by the node"));
        if (received == type) return value;
        if (received == "wait" && this->_waiting) this->_waiting();
    }
    refuse(utils::exception::InternalCode::SocketInit, "no answer from the node");
}

_nodiscard std::string xmesh::compute::Client::submit(const std::filesystem::path& archive, const xmesh::compute::Transfer& progress)
{
    const std::uint64_t size = std::filesystem::file_size(archive);
    std::ifstream file(archive, std::ios::binary);

    if (!file) refuse(utils::exception::InternalCode::Read, "cannot read " + archive.string());

    const std::string digest = x::security::to_hex(x::security::sha256_file(archive));
    std::string id;
    std::string job;
    std::string chunk;
    bool restarted = false;

    // The node knows the upload by its digest and says where it is: after a cut it goes on from there
    const std::function<void(void)> upload = [this, &archive, &progress, &file, &digest, &id, &chunk, size]() {
        this->send_({{"t", "upload"}, {"name", archive.filename().string()}, {"size", size}, {"sha256", digest}});

        const x::app::Value started = this->expect_("upload");
        std::uint64_t offset = started.value("offset", std::uint64_t{0});

        id = started.value("id", "");
        // One piece in flight: the node writes it before the next one
        while (offset < size) {
            chunk.resize(static_cast<std::size_t>(std::min<std::uint64_t>(size - offset, xmesh::compute::CHUNK)));
            file.seekg(static_cast<std::streamoff>(offset));
            file.read(chunk.data(), static_cast<std::streamsize>(chunk.size()));
            if (!file) refuse(utils::exception::InternalCode::Read, "cannot read " + archive.string());
            this->_wire->socket->sendBinary(chunk);

            const std::uint64_t received = this->expect_("received", 120s).value("offset", std::uint64_t{0});

            if (received <= offset) refuse(utils::exception::InternalCode::SocketInit, "the node does not take the capture");
            offset = received;
            this->_moved = std::chrono::steady_clock::now();
            if (progress) progress(offset, size);
        }
    };

    while (true) {
        this->retry_(upload, PATIENCE);
        try {
            // Asked again for the same upload when the answer is lost: the node makes one job
            this->retry_([this, &id, &job]() {
                this->send_({{"t", "submit"}, {"id", id}});
                job = this->expect_("submitted").at("job").value("id", "");
            }, PATIENCE);
            return job;
        } catch (const utils::exception::IException& e) {
            if (restarted || e.info() != "unknown upload") throw; // the node was restarted: sent once more
            restarted = true;
        }
    }
}

_nodiscard x::app::Value xmesh::compute::Client::jobs(void)
{
    this->send_({{"t", "jobs"}});
    return this->expect_("jobs").value("jobs", x::app::Value::array());
}

_nodiscard x::app::Value xmesh::compute::Client::follow(const std::string& id, const xmesh::compute::Watch& watch,
    const std::stop_token& stop)
{
    x::app::Value job;

    // Followed until it ends or the user leaves, however long the computer stays away
    this->retry_([this, &id, &watch, &stop, &job]() {
        std::chrono::steady_clock::time_point asked{};
        std::chrono::steady_clock::time_point heard = std::chrono::steady_clock::now();

        while (!stop.stop_requested()) {
            const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

            // Updates are pushed: asked again only for one missed, and to see a dead connection
            if (now - asked >= 15s) {
                this->send_({{"t", "jobs"}});
                asked = now;
            }

            const std::optional<Message> message = this->_wire->mailbox->take(200ms);

            if (!message || message->binary) {
                if (now - heard > SILENCE) refuse(utils::exception::InternalCode::SocketInit, "no answer from the node");
                continue;
            }
            heard = now;
            this->_moved = now;

            const x::app::Value value = x::app::Value::parse(message->data, nullptr, false);
            const std::string type = value.is_object() ? value.value("t", "") : "";
            x::app::Value found;

            if (type == "error") refuse(utils::exception::InternalCode::InvalidArgument, value.value("message", "refused by the node"));
            if (type == "job") found = value.value("job", x::app::Value::object());
            if (type == "jobs") {
                for (const x::app::Value& listed: value.value("jobs", x::app::Value::array()))
                    if (listed.value("id", "") == id) found = listed;
                if (found.is_null()) refuse(utils::exception::InternalCode::InvalidArgument, "unknown job");
            }
            if (!found.is_object() || found.value("id", "") != id || found == job) continue;
            job = found;
            if (watch) watch(job);

            const std::string state = job.value("state", "");

            if (state == "done" || state == "failed" || state == "cancelled") break;
        }
    }, std::chrono::hours(24 * 365), stop);
    return job;
}

void xmesh::compute::Client::download(const std::string& id, const std::filesystem::path& target,
    const xmesh::compute::Transfer& progress, const bool log)
{
    const std::filesystem::path partial = target.string() + ".part";
    std::ofstream file(partial, std::ios::binary | std::ios::trunc);
    std::uint64_t offset = 0;
    std::uint64_t size = 1;

    if (!file) refuse(utils::exception::InternalCode::Write, "cannot write " + partial.string());
    try {
        while (offset < size) {
            std::optional<Message> data;

            // A piece is written once it is whole: a cut one is asked again
            this->retry_([this, &id, &offset, &size, &data, log]() {
                this->send_({{"t", "download"}, {"id", id}, {"offset", offset}, {"log", log}});
                size = this->expect_("chunk").value("size", std::uint64_t{0});
                data.reset();
                for (int i = 0; i < 300 && (!data || !data->binary); ++i)
                    data = this->_wire->mailbox->take(200ms);
                if (!data || !data->binary || (data->data.empty() && offset < size))
                    refuse(utils::exception::InternalCode::SocketInit, "the node stopped sending the file");
            }, PATIENCE);
            file.write(data->data.data(), static_cast<std::streamsize>(data->data.size()));
            if (!file) refuse(utils::exception::InternalCode::Write, "cannot write " + partial.string());
            offset += data->data.size();
            if (progress) progress(offset, size);
        }
        file.close();
        if (!file) refuse(utils::exception::InternalCode::Write, "cannot write " + partial.string());
        std::filesystem::rename(partial, target);
    } catch (...) {
        std::error_code ignored;

        file.close();
        std::filesystem::remove(partial, ignored); // never a half written model left
        throw;
    }
}

void xmesh::compute::Client::cancel(const std::string& id)
{
    this->send_({{"t", "cancel"}, {"id", id}});
}

void xmesh::compute::Client::remove(const std::string& id)
{
    this->send_({{"t", "remove"}, {"id", id}});
    (void)this->expect_("removed");
}
