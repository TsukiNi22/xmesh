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
##  @file Session.cpp

File Description:
##  Messages of the compute link: nothing but the pairing is answered before the authentication
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/compute/file_piece.hpp"
#include "xmesh/core/compute/protocol.hpp"
#include "xmesh/core/compute/Session.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/app/text.hpp"
#include <algorithm>
#include <utility>

[[noreturn]] static void refuse(const utils::exception::InternalCode code, const std::string& reason)
{
    throw utils::exception::ErrorException(code, reason);
}

// A word of the client, shown on the terminal of this computer: no control character, C1 ones included (C2 80..9F)
_nodiscard static std::string label(const x::app::Value& message, const char* key, const std::size_t limit)
{
    std::string text = message.value(key, "");
    std::size_t end = 0;

    // Cut between two characters, never inside one
    while (end < text.size() && end + x::app::utf8_length(text[end]) <= limit)
        end += x::app::utf8_length(text[end]);
    text.resize(std::min(end, text.size()));

    std::erase_if(text, [](const char c) {return static_cast<unsigned char>(c) < 0x20 || c == 0x7F;});
    for (std::size_t i = 0; i + 1 < text.size();) {
        if (static_cast<unsigned char>(text[i]) == 0xC2 && static_cast<unsigned char>(text[i + 1]) < 0xA0) text.erase(i, 2);
        else ++i;
    }
    return text;
}

_nodiscard bool xmesh::compute::still_admitted(const std::optional<x::security::Device>& device, bool& trusted)
{
    if (!device || device->banned || (trusted && !device->trusted)) return false;
    trusted = device->trusted;
    return true;
}

xmesh::compute::Session::Session(xmesh::compute::Services services, xmesh::compute::Channel channel, std::string address)
: _services{std::move(services)}, _channel{std::move(channel)}, _address{std::move(address)}
{
    /* Nothing */
}

void xmesh::compute::Session::fail_(const std::string& reason)
{
    this->send_({{"t", "error"}, {"message", reason}});
    this->closed();
    this->_channel.close();
}

void xmesh::compute::Session::abandon_(void)
{
    if (this->_upload.empty()) return;
    this->_services.uploads.abandon(this->_upload, this->_claim);
    this->_upload.clear();
}

void xmesh::compute::Session::closed(void)
{
    // A connection cut: an upload with a digest is kept (until pruned) and goes on with the next one
    const std::optional<xmesh::compute::Upload> upload = this->_services.uploads.find(this->_upload, this->_device.id);

    if (!upload || upload->sha256.empty()) this->abandon_();
    this->_upload.clear();
    this->_attempt.reset();
    this->_pending.reset();
    this->_ready = false;
    this->_closed = true;
}

_nodiscard bool xmesh::compute::Session::revoked_(void)
{
    if (xmesh::compute::still_admitted(this->_services.registry.find(this->_device.id), this->_device.trusted)) return false;
    this->_services.tokens.revoke(this->_device.id);
    this->abandon_();
    this->fail_("this device was revoked");
    return true;
}

void xmesh::compute::Session::onText(std::string_view text)
{
    std::string type;

    if (this->_closed) return;
    try {
        const x::app::Value message = x::app::Value::parse(text);

        type = message.value("t", "");
        if (!this->_ready) {
            if (type == "hello" && !this->_attempt) this->hello_(message);
            else if (type == "auth" && this->_attempt && !this->_pending) this->auth_(message);
            else this->fail_("authentication needed");
        } else if (!this->revoked_()) {
            this->command_(type, message);
        }
    } catch (const utils::exception::IException& e) {
        if (this->_ready) this->send_({{"t", "error"}, {"message", e.info()}, {"request", type}});
        else this->fail_(e.info());
    } catch (const std::exception&) { // not JSON, or a value of the wrong type
        this->fail_("malformed message");
    }
}

void xmesh::compute::Session::onBinary(std::string_view data)
{
    if (this->_closed) return;
    if (!this->_ready) return this->fail_("authentication needed");
    if (this->revoked_()) return;
    try {
        if (this->_upload.empty()) refuse(utils::exception::InternalCode::InvalidArgument, "no upload under way");
        this->_offset = this->_services.uploads.write(this->_upload, this->_device.id, this->_offset, data);
        this->send_({{"t", "received"}, {"id", this->_upload}, {"offset", this->_offset}});
    } catch (const utils::exception::IException& e) {
        this->abandon_();
        this->send_({{"t", "error"}, {"message", e.info()}, {"request", "upload"}});
    }
}

void xmesh::compute::Session::hello_(const x::app::Value& message)
{
    const std::string device = message.value("device", "");
    const std::optional<std::string> refusal = this->_services.auth.refusal(this->_address, device);
    const std::optional<x::security::Bytes> nonce = x::security::from_hex(message.value("nonce", ""));

    if (refusal) return this->fail_(*refusal);
    if (!nonce || nonce->empty()) return this->fail_("malformed message");

    this->_attempt = x::security::AuthAttempt{x::security::HostAuth::nonce(), *nonce, device, this->_address};
    this->_device = this->_services.registry.find(device).value_or(x::security::Device{});
    this->_device.name = label(message, "name", 64);
    this->_device.kind = label(message, "kind", 8);
    this->_device.os = label(message, "os", 32);
    this->_device.address = this->_address;

    x::app::Value challenge = this->_services.auth.challenge(*this->_attempt, xmesh::compute::PROTOCOL);

    challenge["host"] = this->_services.host;
    this->send_(challenge);
}

void xmesh::compute::Session::auth_(const x::app::Value& message)
{
    const x::security::AuthDecision decision = this->_services.auth.verify(*this->_attempt, message);

    if (!decision.accepted) return this->fail_(decision.reason);
    if (this->_services.auth.needsApproval(decision)) {
        this->_pending = decision;
        this->send_({{"t", "wait"}, {"message", "confirm on the PC"}});
        this->_channel.ask(this->_device);
        return;
    }
    this->welcome_(decision, false);
}

void xmesh::compute::Session::decide(const xmesh::compute::Answer answer)
{
    if (!this->_pending) return;

    const x::security::AuthDecision decision = *this->_pending;

    this->_pending.reset();
    if (answer != xmesh::compute::Answer::Yes) return this->fail_(std::string(xmesh::compute::refusal(answer)));
    try {
        this->welcome_(decision, true);
    } catch (const utils::exception::IException& e) {
        this->fail_(e.info());
    }
}

void xmesh::compute::Session::welcome_(const x::security::AuthDecision& decision, const bool approved)
{
    const x::app::Value admitted = this->_services.auth.admit(decision, this->_device);

    // Accepted here: not asked again
    if (approved) {
        this->_services.registry.setTrusted(this->_device.id, true);
        this->_device.trusted = true;
    }
    x::app::Value welcome = {
        {"t", "welcome"},
        {"v", xmesh::compute::PROTOCOL},
        {"proof", decision.proof},
        {"host", this->_services.host},
        {"token", this->_services.tokens.issue(this->_device.id, this->_device.trusted)},
    };

    if (!admitted.is_null()) welcome["device"] = admitted;
    this->_ready = true;
    this->send_(welcome);
}

void xmesh::compute::Session::command_(const std::string& type, const x::app::Value& message)
{
    const std::string id = message.value("id", "");

    if (type == "upload") {
        const xmesh::compute::Upload upload = this->_services.uploads.begin(this->_device.id, message.value("name", ""),
            message.value("size", std::uint64_t{0}), message.value("sha256", ""));

        // One upload per session: the one it leaves is removed
        if (upload.id != this->_upload) this->abandon_();
        this->_upload = upload.id;
        this->_claim = upload.claim;
        this->_offset = upload.received;
        this->send_({{"t", "upload"}, {"id", upload.id}, {"offset", upload.received}, {"chunk", xmesh::compute::CHUNK}});
    } else if (type == "submit") {
        const xmesh::compute::QueuedJob job = xmesh::compute::submit_upload(this->_services.uploads, this->_services.queue,
            id, this->_device.id);

        if (id == this->_upload) this->_upload.clear();
        this->send_({{"t", "submitted"}, {"job", xmesh::compute::job_json(job)}});
    } else if (type == "jobs") {
        x::app::Value jobs = x::app::Value::array();

        for (const xmesh::compute::QueuedJob& job: this->_services.queue.jobs(this->_device.id))
            jobs.push_back(xmesh::compute::job_json(job));
        this->send_({{"t", "jobs"}, {"jobs", jobs}});
    } else if (type == "cancel") {
        this->_services.queue.cancel(id, this->_device.id);
    } else if (type == "remove") {
        this->_services.queue.remove(id, this->_device.id);
        this->send_({{"t", "removed"}, {"id", id}});
    } else if (type == "download") {
        this->download_(id, message.value("offset", std::uint64_t{0}), message.value("log", false));
    } else {
        refuse(utils::exception::InternalCode::InvalidArgument, "unknown request");
    }
}

void xmesh::compute::Session::download_(const std::string& id, const std::uint64_t offset, const bool log)
{
    const std::filesystem::path file = log ? this->_services.queue.buildLog(id, this->_device.id)
        : this->_services.queue.result(id, this->_device.id);
    const xmesh::compute::FilePiece piece = xmesh::compute::read_piece(file, offset);

    this->send_({{"t", "chunk"}, {"id", id}, {"offset", offset}, {"size", piece.size}});
    this->_channel.binary(piece.data);
}

void xmesh::compute::Session::push(const xmesh::compute::QueuedJob& job)
{
    if (this->_ready && job.owner == this->_device.id) this->send_({{"t", "job"}, {"job", xmesh::compute::job_json(job)}});
}
