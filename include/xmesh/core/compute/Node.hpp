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
##  @file Node.hpp

File Description:
##  The compute node: TLS server of the paired devices, their jobs run one at a time
\**************************************************************/

#ifndef XMESH_NODE_H
    #define XMESH_NODE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                       // _nodiscard
    #include "UploadStore.hpp"                       // xmesh::compute::UploadStore
    #include "protocol.hpp"                          // xmesh::compute::DEFAULT_PORT
    #include "question.hpp"                          // xmesh::compute::Approve, Gate
    #include "JobQueue.hpp"                          // xmesh::compute::JobQueue, Builder, QueueListener
    #include "Session.hpp"                           // xmesh::compute::Session
    #include "HttpApi.hpp"                           // xmesh::compute::HttpApi
    #include "Tokens.hpp"                            // xmesh::compute::Tokens
    #include <x/security/pairing/DeviceRegistry.hpp> // x::security::DeviceRegistry, Device
    #include <x/security/pairing/PairingCode.hpp>    // x::security::PairingCode
    #include <x/security/pairing/HostAuth.hpp>       // x::security::HostAuth
    #include <x/security/tls/Certificate.hpp>        // x::security::Certificate
    #include <x/net/http/Server.hpp>                 // x::net::Server, Handler
    #include <x/app/job/Worker.hpp>                  // x::app::Worker, Backlog
    #include <x/net/loop/Loop.hpp>                   // x::net::Loop
    #include <filesystem>                            // std::filesystem
    #include <functional>                            // std::function
    #include <optional>                              // std::optional
    #include <cstdint>                               // std::uint16_t, std::uint64_t
    #include <cstddef>                               // std::size_t
    #include <chrono>                                // std::chrono::milliseconds
    #include <memory>                                // std::unique_ptr, std::shared_ptr
    #include <string>                                // std::string
    #include <vector>                                // std::vector
    #include <set>                                   // std::set

namespace xmesh::compute { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct NodeOptions {
    std::filesystem::path folder; // certificate, devices, uploads, jobs
    std::string address = "0.0.0.0"; // of every interface: the phone is on the network
    std::uint16_t port = xmesh::compute::DEFAULT_PORT; // 0: any free one
    bool confirm = true; // a device not trusted yet also needs a local yes
    std::chrono::milliseconds pairing{30000}; // a link not paired by then is closed, the wait for the local yes not counted
    std::size_t unpaired = 16; // links not paired yet at once, the oldest one closed beyond
    std::size_t unpairedPerAddress = 4; // the same for one address, not for a loopback one (tunnel, proxy: everyone)
};

// A link not paired yet, as the choice of the one to close sees it
struct UnpairedLink {
    std::string address;
    std::uint64_t arrival = 0; // the lowest is the oldest
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * The loop receives and sends, the worker runs the sessions and the API: what a message or a request
 * costs (disk, digest, key derivation) never stops the other connections
*/
class Node {
    private:
        struct Peer; // one websocket and its session

        xmesh::compute::NodeOptions _options;
        xmesh::compute::Gate _gate; // asked on the worker thread
        x::security::Certificate _certificate;
        x::security::DeviceRegistry _registry;
        x::security::PairingCode _code;
        std::unique_ptr<x::security::HostAuth> _auth; // needs the fingerprint of the certificate
        x::net::Loop _loop; // before what posts to it
        xmesh::compute::UploadStore _uploads;
        xmesh::compute::JobQueue _queue;
        xmesh::compute::Tokens _tokens;
        std::unique_ptr<xmesh::compute::HttpApi> _api;
        std::unique_ptr<x::net::Server> _server;
        std::set<std::shared_ptr<Peer>> _peers; // on the loop only
        std::uint64_t _arrivals = 0; // links accepted, gives their age
        xmesh::compute::QueueListener _report;
        std::filesystem::file_time_type _registryTime;
        x::app::Worker _worker; // last: what is left is run while the rest still exists

        // ---------- Pre-Function -------- //
        _nodiscard xmesh::compute::Services services_(void);
        void accept_(std::shared_ptr<x::net::WebSocket> socket, const std::string& address);
        // A call of a session, on the worker. From any thread
        void post_(std::shared_ptr<Peer> peer, std::function<void(xmesh::compute::Session&)> call);
        // A message of a client, on the loop: queued, the connection closed when too much waits
        void deliver_(const std::shared_ptr<Peer>& peer, std::string data, const bool binary);
        void forget_(const std::shared_ptr<Peer> peer); // out of the node, its session closed. By value: may be in _peers
        void room_(const std::string& address); // for one more link of this address
        void cancelGone_(void); // jobs of a removed or banned device. On the worker, or before the threads start
        void reload_(void); // devices changed by another process (revoke, trust)

    public:
        // ---------- Pre-Function -------- //
        // `pages` answers what is not the link nor the API. Throws SocketInit: port taken. Throws Encryption, Read, Write
        void start(x::net::Handler pages);
        void stop(void);
        _nodiscard std::vector<std::string> addresses(void) const; // of the local network and the tailnet
        _nodiscard std::string link(const std::string& address) const; // xmesh://address:port?fp=..&code=..

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline std::uint16_t port(void) const              {return this->_server ? this->_server->port() : 0;}; // 0: not started
        _nodiscard inline std::string fingerprint(void) const         {return x::security::fingerprint_short(this->_certificate.fingerprint());}; // to compare on the client
        _nodiscard inline x::security::PairingCode& code(void)        {return this->_code;};
        _nodiscard inline x::security::DeviceRegistry& registry(void) {return this->_registry;};
        _nodiscard inline xmesh::compute::JobQueue& queue(void)       {return this->_queue;};
        /* setter */
        inline void setReport(xmesh::compute::QueueListener report) {this->_report = std::move(report);}; // before start()

        // ---------- Constructor --------- //
        Node(xmesh::compute::NodeOptions options, xmesh::compute::Builder builder, xmesh::compute::Approve approve = {});

        // ----------- Destructor --------- //
        ~Node();
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// The folder of a node below the data folder of the application, shared with the `devices` command
_nodiscard inline std::filesystem::path node_folder(const std::filesystem::path& data) {return data / "node";};
// Index of the link to close so one more of this address fits, nullopt: there is room
_nodiscard std::optional<std::size_t> link_to_close(const std::vector<xmesh::compute::UnpairedLink>& links, const std::string& address,
    const std::size_t total, const std::size_t perAddress);

} // namespace end

#endif /* XMESH_NODE_H */
