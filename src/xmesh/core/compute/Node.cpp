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
##  @file Node.cpp

File Description:
##  The loop owns the connections, the worker the sessions, the queue its own thread
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/compute/Node.hpp"
#include "x/security/pairing/code.hpp"
#include "x/net/socket/interfaces.hpp"
#include "x/net/socket/IpAddress.hpp"
#include "x/security/tls/Context.hpp"
#include "x/net/http/WebSocket.hpp"
#include "x/app/paths/files.hpp"
#include "x/app/system.hpp"
#include <iostream>
#include <utility>

static constexpr std::chrono::seconds REQUEST_TIMEOUT{60}; // a piece over a slow network
static constexpr std::chrono::hours UPLOAD_IDLE{1}; // of an upload over HTTP, where no disconnect is seen
static constexpr std::size_t BACKLOG = 2 * xmesh::compute::MAX_BODY; // waiting for the worker, per connection
static constexpr std::size_t MESSAGE_COST = 1024; // counted for each message: the empty ones are not free

struct xmesh::compute::Node::Peer {
    std::weak_ptr<x::net::WebSocket> socket;
    std::unique_ptr<xmesh::compute::Session> session; // called on the worker only
    x::app::Backlog backlog{BACKLOG};
    std::string address;
    std::uint64_t arrival = 0; // the lowest is the oldest
    std::size_t deadline = 0; // timer of the pairing, 0: none
    bool waiting = false; // on the loop: the local yes is asked
    bool paired = false; // on the loop
    bool reported = false; // on the worker: the loop was told it is paired
};

static std::filesystem::path prepared(const std::filesystem::path& folder)
{
    x::app::make_private_folder(folder);
    return folder;
}

xmesh::compute::Node::Node(xmesh::compute::NodeOptions options, xmesh::compute::Builder builder, xmesh::compute::Approve approve)
: _options{std::move(options)}, _gate{std::move(approve)}, _certificate{prepared(_options.folder)},
    _registry{_options.folder}, _uploads{_options.folder / "uploads"}, _queue{_options.folder, std::move(builder)}
{
    /* Nothing */
}

xmesh::compute::Node::~Node()
{
    this->stop();
}

_nodiscard xmesh::compute::Services xmesh::compute::Node::services_(void)
{
    return {*this->_auth, this->_registry, this->_uploads, this->_queue, this->_tokens, x::app::host_name()};
}

void xmesh::compute::Node::start(x::net::Handler pages)
{
    x::security::CertificateOptions certificate;
    x::security::HostPolicy policy;
    x::net::ServerOptions server;

    certificate.app = "xmesh";
    certificate.addresses = this->addresses();
    this->_certificate.load(certificate);
    this->_registry.load();

    policy.approval = this->_options.confirm ? x::security::Approval::Untrusted : x::security::Approval::Never;
    this->_auth = std::make_unique<x::security::HostAuth>(xmesh::compute::APP, this->_code, this->_registry,
        this->_certificate.fingerprint(), policy);
    this->_api = std::make_unique<xmesh::compute::HttpApi>(this->services_());
    this->_server = std::make_unique<x::net::Server>(this->_loop);

    this->_server->route("GET", "/", [](const x::net::Request&) {
        return x::net::Response{303, "text/plain; charset=utf-8", "", {{"Location", "/link.html"}}, {}};
    });
    // Read and written on the worker, after the messages already received: the loop only sends
    for (const char* method: {"GET", "POST"})
        this->_server->routeAsync(method, "/api/*", [this](const x::net::Request& request, x::net::Reply reply) {
            this->_worker.post([this, request = request, reply = std::move(reply)]() {reply(this->_api->handle(request));});
        });
    this->_server->websocket("/link", [this](std::shared_ptr<x::net::WebSocket> socket, const x::net::Request& request) {
        this->accept_(std::move(socket), request.peer.text());
    }, [](const x::net::Request& request) {
        const std::string_view origin = request.header("origin");

        // A page of another site cannot open the link from a browser of the network
        return origin.empty() || origin == "https://" + std::string(request.header("host"));
    });
    this->_server->fallback(std::move(pages));
    this->_server->filter([this](const x::net::IpAddress& address) {return !this->_registry.addressBan(address.text());});

    this->_queue.setListener([this](const xmesh::compute::QueuedJob& job) {
        if (this->_report) this->_report(job);
        this->_loop.post([this, job]() {
            for (const std::shared_ptr<Peer>& peer: this->_peers)
                this->post_(peer, [job](xmesh::compute::Session& session) {session.push(job);});
        });
    });

    server.address = this->_options.address;
    server.port = this->_options.port;
    server.requestTimeout = REQUEST_TIMEOUT;
    server.limits.body = xmesh::compute::MAX_BODY;
    server.frames.message = xmesh::compute::MAX_BODY;
    this->_server->listen(server, std::make_shared<x::security::Context>(x::security::Context::server(this->_certificate.identity())));
    // After the listen: a second node on the same folder stops there and removes nothing
    this->_uploads.clear();
    // Before the queue: a job of a device removed while the node was stopped never starts
    this->cancelGone_();

    (void)this->_loop.every(std::chrono::seconds(1), [this]() {
        (void)this->_code.refresh();
        this->reload_();
        this->_worker.post([this]() {this->_uploads.prune(UPLOAD_IDLE);});
    });
    this->_loop.start();
    this->_queue.start();
}

void xmesh::compute::Node::stop(void)
{
    if (!this->_server) return;
    this->_loop.invoke([this]() {
        std::set<std::shared_ptr<Peer>> peers;

        this->_server->stop();
        peers.swap(this->_peers);
        for (const std::shared_ptr<Peer>& peer: peers) {
            if (const std::shared_ptr<x::net::WebSocket> socket = peer->socket.lock()) socket->close();
            this->post_(peer, [](xmesh::compute::Session& session) {session.closed();});
        }
    });
    this->_queue.stop();
    this->_worker.wait();
    this->_loop.stop();
    this->_uploads.clear();
    this->_server.reset();
}

void xmesh::compute::Node::forget_(const std::shared_ptr<Peer> peer)
{
    this->_loop.cancel(peer->deadline);
    // Once: stop() takes the peers before it closes them
    if (this->_peers.erase(peer) != 0) this->post_(peer, [](xmesh::compute::Session& session) {session.closed();});
}

_nodiscard std::optional<std::size_t> xmesh::compute::link_to_close(const std::vector<xmesh::compute::UnpairedLink>& links,
    const std::string& address, const std::size_t total, const std::size_t perAddress)
{
    // Every peer of a tunnel or a proxy comes from a loopback address: a count per address would be one for all
    const std::optional<x::net::IpAddress> parsed = x::net::IpAddress::parse(address);
    const bool shared = parsed && parsed->isLoopback();
    std::optional<std::size_t> oldest;
    std::optional<std::size_t> same; // oldest of this address
    std::size_t here = 0;

    for (std::size_t i = 0; i < links.size(); ++i) {
        if (!oldest || links[i].arrival < links[*oldest].arrival) oldest = i;
        if (links[i].address != address) continue;
        ++here;
        if (!same || links[i].arrival < links[*same].arrival) same = i;
    }
    if (!shared && here >= perAddress) return same;
    if (links.size() >= total) return oldest;
    return std::nullopt;
}

void xmesh::compute::Node::room_(const std::string& address)
{
    std::vector<std::shared_ptr<Peer>> peers;
    std::vector<xmesh::compute::UnpairedLink> links;

    // A link that waits for the local yes gave the code: never closed here
    for (const std::shared_ptr<Peer>& peer: this->_peers) {
        if (peer->paired || peer->waiting) continue;
        peers.push_back(peer);
        links.push_back({peer->address, peer->arrival});
    }

    // The new one gets in: the oldest of its address or of all leaves
    const std::optional<std::size_t> found = xmesh::compute::link_to_close(links, address, this->_options.unpaired,
        this->_options.unpairedPerAddress);

    if (!found) return;

    const std::shared_ptr<Peer> gone = peers[*found];
    const std::shared_ptr<x::net::WebSocket> socket = gone->socket.lock();

    this->forget_(gone);
    if (socket) socket->abort();
}

void xmesh::compute::Node::cancelGone_(void)
{
    // A running one is stopped as by the cancel of its owner
    for (const std::string& id: xmesh::compute::jobs_without_device(this->_queue.jobs(), this->_registry.devices())) {
        // Removed meanwhile, or the list not written (cancelled in memory all the same): the next ones still are
        try {
            this->_queue.cancel(id);
        } catch (const utils::exception::IException& e) {
            std::cerr << e.formated() << std::endl;
        }
    }
}

void xmesh::compute::Node::reload_(void)
{
    std::error_code error;
    const std::filesystem::file_time_type time = std::filesystem::last_write_time(this->_registry.file(), error);

    if (error || time == this->_registryTime) return;
    this->_registryTime = time;
    try {
        this->_registry.load();
    } catch (const utils::exception::IException&) {
        // Read while written: the next second reads it
        this->_registryTime = {};
        return;
    }
    // On the worker: the trust of a device is written there, never seen halfway between two calls
    this->_worker.post([this]() {
        this->_tokens.review([this](const std::string& device, bool& trusted) {
            return xmesh::compute::still_admitted(this->_registry.find(device), trusted);
        });
        this->cancelGone_();
    });
    for (const std::shared_ptr<Peer>& peer: this->_peers)
        this->post_(peer, [](xmesh::compute::Session& session) {session.review();});
}

void xmesh::compute::Node::accept_(std::shared_ptr<x::net::WebSocket> socket, const std::string& address)
{
    const std::shared_ptr<Peer> peer = std::make_shared<Peer>();
    const std::weak_ptr<Peer> weak = peer;
    const std::weak_ptr<x::net::WebSocket> wire = socket;
    xmesh::compute::Channel channel;

    channel.text = [wire](const std::string& data) {if (const std::shared_ptr<x::net::WebSocket> open = wire.lock()) open->sendText(data);};
    channel.binary = [wire](const std::string& data) {if (const std::shared_ptr<x::net::WebSocket> open = wire.lock()) open->sendBinary(data);};
    channel.close = [wire]() {if (const std::shared_ptr<x::net::WebSocket> open = wire.lock()) open->close(1008, "refused");};
    channel.ask = [this, weak](const x::security::Device& device) {
        // The answer has its own delay
        this->_loop.post([this, weak]() {
            if (const std::shared_ptr<Peer> open = weak.lock()) {
                this->_loop.cancel(open->deadline);
                open->waiting = true;
            }
        });
        this->_gate.ask(device, [this, weak](const xmesh::compute::Answer answer) {
            if (const std::shared_ptr<Peer> open = weak.lock())
                this->post_(open, [answer](xmesh::compute::Session& session) {session.decide(answer);});
        });
    };

    this->room_(address);
    peer->socket = socket;
    peer->address = address;
    peer->arrival = ++this->_arrivals;
    peer->session = std::make_unique<xmesh::compute::Session>(this->services_(), std::move(channel), address);
    socket->onText([this, weak](std::string_view text) {
        if (const std::shared_ptr<Peer> open = weak.lock()) this->deliver_(open, std::string(text), false);
    });
    socket->onBinary([this, weak](std::string_view data) {
        if (const std::shared_ptr<Peer> open = weak.lock()) this->deliver_(open, std::string(data), true);
    });
    socket->onClose([this, weak]() {
        if (const std::shared_ptr<Peer> open = weak.lock()) this->forget_(open);
    });
    this->_peers.insert(peer);
    peer->deadline = this->_loop.after(this->_options.pairing, [this, weak]() {
        const std::shared_ptr<Peer> open = weak.lock();

        if (!open || open->paired || open->waiting) return;

        const std::shared_ptr<x::net::WebSocket> late = open->socket.lock();

        this->forget_(open);
        if (late) late->close(1008, "pairing timeout");
    });
}

void xmesh::compute::Node::post_(std::shared_ptr<Peer> peer, std::function<void(xmesh::compute::Session&)> call)
{
    // The peer is held until the call ends
    this->_worker.post([this, peer = std::move(peer), call = std::move(call)]() {
        try {
            call(*peer->session);
        } catch (const std::exception&) {
            // Not an answer of the protocol: the client is told by the close
            if (const std::shared_ptr<x::net::WebSocket> open = peer->socket.lock()) open->close(1011, "internal error");
        }
        if (peer->reported || !peer->session->ready()) return;
        peer->reported = true;
        this->_loop.post([this, peer]() {
            this->_loop.cancel(peer->deadline);
            peer->paired = true;
        });
    });
}

void xmesh::compute::Node::deliver_(const std::shared_ptr<Peer>& peer, std::string data, const bool binary)
{
    const std::size_t cost = data.size() + MESSAGE_COST;

    // Pairing needs a few short texts. A client sends a piece after the answer to its upload: paired by then
    if (!peer->paired && (binary || data.size() > xmesh::compute::MAX_UNPAIRED_MESSAGE)) {
        if (const std::shared_ptr<x::net::WebSocket> open = peer->socket.lock()) open->close(1009, "too large before pairing");
        return;
    }
    if (!peer->backlog.add(cost)) {
        if (const std::shared_ptr<x::net::WebSocket> open = peer->socket.lock()) open->close(1009, "too much at once");
        return;
    }
    // The backlog lives in the peer the task holds
    this->post_(peer, [data = std::move(data), binary, cost, &backlog = peer->backlog](xmesh::compute::Session& session) {
        backlog.done(cost);
        if (binary) session.onBinary(data);
        else session.onText(data);
    });
}

_nodiscard std::vector<std::string> xmesh::compute::Node::addresses(void) const
{
    const std::vector<x::net::Interface> all = x::net::interfaces();
    std::vector<std::string> addresses;

    for (const x::net::Interface& interface: x::net::lan_interfaces(all))
        addresses.push_back(interface.address.text());
    if (const std::optional<x::net::IpAddress> tailnet = x::net::tailscale_address(all)) addresses.push_back(tailnet->text());
    return addresses;
}

_nodiscard std::string xmesh::compute::Node::link(const std::string& address) const
{
    return "xmesh://" + address + ":" + std::to_string(this->port())
        + "?fp=" + x::security::fingerprint_text(this->_certificate.fingerprint())
        + "&code=" + x::security::normalize_code(this->_code.display());
}
