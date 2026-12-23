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
##  The loop owns the connections, the queue its own thread
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/compute/Node.hpp"
#include "x/security/pairing/code.hpp"
#include "x/net/socket/interfaces.hpp"
#include "x/security/tls/Context.hpp"
#include "x/net/http/WebSocket.hpp"
#include "x/app/paths/files.hpp"
#include "x/app/system.hpp"
#include <utility>

static constexpr std::chrono::seconds REQUEST_TIMEOUT{60}; // a piece over a slow network
static constexpr std::chrono::hours UPLOAD_AGE{7 * 24};

struct xmesh::compute::Node::Peer {
    std::weak_ptr<x::net::WebSocket> socket;
    std::unique_ptr<xmesh::compute::Session> session;
};

static std::filesystem::path prepared(const std::filesystem::path& folder)
{
    x::app::make_private_folder(folder);
    return folder;
}

xmesh::compute::Node::Node(xmesh::compute::NodeOptions options, xmesh::compute::Builder builder, xmesh::compute::Approve approve)
: _options{std::move(options)}, _approve{std::move(approve)}, _certificate{prepared(_options.folder)},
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
    this->_uploads.prune(UPLOAD_AGE);

    policy.approval = this->_options.confirm ? x::security::Approval::Untrusted : x::security::Approval::Never;
    this->_auth = std::make_unique<x::security::HostAuth>(xmesh::compute::APP, this->_code, this->_registry,
        this->_certificate.fingerprint(), policy);
    this->_api = std::make_unique<xmesh::compute::HttpApi>(this->services_());
    this->_server = std::make_unique<x::net::Server>(this->_loop);

    this->_server->route("GET", "/", [](const x::net::Request&) {
        return x::net::Response{303, "text/plain; charset=utf-8", "", {{"Location", "/link.html"}}};
    });
    this->_server->route("GET", "/api/*", [this](const x::net::Request& request) {return this->_api->handle(request);});
    this->_server->route("POST", "/api/*", [this](const x::net::Request& request) {return this->_api->handle(request);});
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
                peer->session->push(job);
        });
    });

    server.address = this->_options.address;
    server.port = this->_options.port;
    server.requestTimeout = REQUEST_TIMEOUT;
    server.limits.body = xmesh::compute::MAX_BODY;
    server.frames.message = xmesh::compute::MAX_BODY;
    this->_server->listen(server, std::make_shared<x::security::Context>(x::security::Context::server(this->_certificate.identity())));

    (void)this->_loop.every(std::chrono::seconds(1), [this]() {
        (void)this->_code.refresh();
        this->reload_();
    });
    this->_loop.start();
    this->_queue.start();
}

void xmesh::compute::Node::stop(void)
{
    if (!this->_server) return;
    this->_loop.invoke([this]() {
        this->_server->stop();
        for (const std::shared_ptr<Peer>& peer: std::set<std::shared_ptr<Peer>>(this->_peers))
            if (const std::shared_ptr<x::net::WebSocket> socket = peer->socket.lock()) socket->close();
        this->_peers.clear();
    });
    this->_queue.stop();
    this->_loop.stop();
    this->_server.reset();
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
    }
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
        const std::function<void(const bool)> answer = [this, weak](const bool accepted) {
            this->_loop.post([weak, accepted]() {if (const std::shared_ptr<Peer> open = weak.lock()) open->session->decide(accepted);});
        };

        if (this->_approve) this->_approve(device, answer);
        else answer(false);
    };

    peer->socket = socket;
    peer->session = std::make_unique<xmesh::compute::Session>(this->services_(), std::move(channel), address);
    // The peer is held during each call: a close inside it does not free it
    socket->onText([weak](std::string_view text) {if (const std::shared_ptr<Peer> open = weak.lock()) open->session->onText(text);});
    socket->onBinary([weak](std::string_view data) {if (const std::shared_ptr<Peer> open = weak.lock()) open->session->onBinary(data);});
    socket->onClose([this, weak]() {if (const std::shared_ptr<Peer> open = weak.lock()) (void)this->_peers.erase(open);});
    this->_peers.insert(peer);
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
