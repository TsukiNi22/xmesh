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
##  @file Client.hpp

File Description:
##  The desktop client of a compute node: pairing, sending a capture, fetching its model
\**************************************************************/

#ifndef XMESH_CLIENT_H
    #define XMESH_CLIENT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "x/app/settings/access.hpp" // x::app::Value
    #include "protocol.hpp"              // xmesh::compute::DEFAULT_PORT
    #include <string_view>               // std::string_view
    #include <filesystem>                // std::filesystem::path
    #include <functional>                // std::function
    #include <stop_token>                // std::stop_token
    #include <optional>                  // std::optional
    #include <cstdint>                   // std::uint64_t, std::uint16_t
    #include <memory>                    // std::unique_ptr
    #include <chrono>                    // std::chrono::seconds
    #include <string>                    // std::string

namespace xmesh::compute { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// Where a node is, and what its link said
struct Target {
    std::string host;
    std::uint16_t port = xmesh::compute::DEFAULT_PORT;
    std::string fingerprint; // hexadecimal sha256 of its certificate, empty: not given
    std::string code; // empty: not given
};

//----------------------------------------------------------------//
/* TYPEDEF */
using Transfer = std::function<void(const std::uint64_t done, const std::uint64_t total)>;
using Watch = std::function<void(const x::app::Value& job)>; // its JSON, on each change

//----------------------------------------------------------------//
/* CLASS */

/*
 * Blocking calls on one connection. The certificate of a node is pinned at the first pairing (knownHosts),
 * another one is refused. Every call throws SocketInit (connection) or InvalidArgument (refused by the node).
 * After the first connection, a lost one is made again by submit, follow and download, which go on where they were
*/
class Client {
    private:
        struct Wire; // loop, socket and received messages

        std::unique_ptr<Wire> _wire;
        std::filesystem::path _knownHosts;
        std::string _name; // of this device, shown on the node
        std::string _host; // name of the node
        std::function<void(void)> _waiting; // the node asks its user
        std::function<void(const std::chrono::seconds)> _lost; // another attempt comes after this delay
        std::optional<xmesh::compute::Target> _target; // of connect()
        std::chrono::steady_clock::time_point _moved; // when the work last went forward

        // ---------- Pre-Function -------- //
        void open_(void); // a new connection to _target
        void close_(void);
        // Runs `step` until it passes, connecting again after a growing delay when the connection is lost. Given up
        // when the work did not go forward (_moved) for `patience`, or returns without it when stopped
        void retry_(const std::function<void(void)>& step, const std::chrono::seconds patience, const std::stop_token& stop = {});
        void send_(const x::app::Value& message);
        // The next message of this type, job updates skipped. Throws: error from the node, closed, timeout
        _nodiscard x::app::Value expect_(std::string_view type, const std::chrono::seconds timeout = std::chrono::seconds(60));

    public:
        // ---------- Pre-Function -------- //
        void connect(const xmesh::compute::Target& target);
        // Uploaded then queued, an upload cut goes on at its offset. Returns the job id
        _nodiscard std::string submit(const std::filesystem::path& archive, const xmesh::compute::Transfer& progress = {});
        // Waits for the end of the job and returns it, or its last state when stopped
        _nodiscard x::app::Value follow(const std::string& id, const xmesh::compute::Watch& watch = {}, const std::stop_token& stop = {});
        void download(const std::string& id, const std::filesystem::path& target, const xmesh::compute::Transfer& progress = {},
            const bool log = false); // log: the build log instead of the model
        _nodiscard x::app::Value jobs(void); // array
        void cancel(const std::string& id);
        void remove(const std::string& id);

        // ------------ Function ---------- //
        /* setter */
        inline void setWaiting(std::function<void(void)> waiting)                 {this->_waiting = std::move(waiting);}; // called while a yes is waited for
        inline void setLost(std::function<void(const std::chrono::seconds)> lost) {this->_lost = std::move(lost);}; // called before another attempt
        /* getter */
        _nodiscard inline const std::string& host(void) const {return this->_host;};

        // ---------- Constructor --------- //
        Client(std::filesystem::path knownHosts, std::string name);

        // ----------- Destructor --------- //
        ~Client();
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// "host", "host:port" or "xmesh://host:port?fp=AB:CD..&code=..". nullopt: not one
_nodiscard std::optional<xmesh::compute::Target> parse_target(std::string_view text);

} // namespace end

#endif /* XMESH_CLIENT_H */
