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
##  @file Session.hpp

File Description:
##  The compute link of one client: pairing, then upload, jobs and download
\**************************************************************/

#ifndef XMESH_SESSION_H
    #define XMESH_SESSION_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                       // _nodiscard
    #include "x/app/settings/access.hpp"             // x::app::Value
    #include "UploadStore.hpp"                       // xmesh::compute::UploadStore
    #include "question.hpp"                          // xmesh::compute::Answer
    #include "JobQueue.hpp"                          // xmesh::compute::JobQueue, QueuedJob
    #include "Tokens.hpp"                            // xmesh::compute::Tokens
    #include <x/security/pairing/DeviceRegistry.hpp> // x::security::DeviceRegistry, Device
    #include <x/security/pairing/HostAuth.hpp>       // x::security::HostAuth, AuthAttempt, AuthDecision
    #include <string_view>                           // std::string_view
    #include <functional>                            // std::function
    #include <optional>                              // std::optional
    #include <string>                                // std::string

namespace xmesh::compute { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// Everything outlives the sessions
struct Services {
    x::security::HostAuth& auth;
    x::security::DeviceRegistry& registry;
    xmesh::compute::UploadStore& uploads;
    xmesh::compute::JobQueue& queue;
    xmesh::compute::Tokens& tokens;
    std::string host; // name of this machine
};

// How a session reaches its client
struct Channel {
    std::function<void(const std::string&)> text;
    std::function<void(const std::string&)> binary;
    std::function<void(void)> close;
    std::function<void(const x::security::Device&)> ask; // a local approval is needed: answered by decide()
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * Client messages: hello, auth, then upload, submit, jobs, cancel, remove, download. A binary message
 * is the next piece of the upload. An upload not submitted is removed when the session ends or fails, unless it has a sha256: it then goes on.
 * Without transport, not thread safe: one thread calls it, the calls may read and write files
*/
class Session {
    private:
        xmesh::compute::Services _services;
        xmesh::compute::Channel _channel;
        std::string _address;
        std::optional<x::security::AuthAttempt> _attempt; // after the hello
        std::optional<x::security::AuthDecision> _pending; // waits for the local approval
        x::security::Device _device;
        std::string _upload; // id, empty: none
        std::uint64_t _claim = 0; // of this session on it
        std::uint64_t _offset = 0; // of its next piece
        bool _ready = false; // authenticated
        bool _closed = false; // no message is read anymore

        // ---------- Pre-Function -------- //
        void fail_(const std::string& reason); // error message then close
        void hello_(const x::app::Value& message);
        void auth_(const x::app::Value& message);
        void welcome_(const x::security::AuthDecision& decision, const bool approved);
        void command_(const std::string& type, const x::app::Value& message);
        void download_(const std::string& id, const std::uint64_t offset, const bool log);
        void abandon_(void); // the unfinished upload removed
        _nodiscard bool revoked_(void); // true: closed, the device is not there anymore

        // ------------ Function ---------- //
        inline void send_(const x::app::Value& message) {this->_channel.text(message.dump());};

    public:
        // ---------- Pre-Function -------- //
        void onText(std::string_view text);
        void onBinary(std::string_view data);
        void decide(const xmesh::compute::Answer answer); // of the local approval
        void push(const xmesh::compute::QueuedJob& job); // sent when it is a job of this device
        void closed(void); // the connection is gone

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline bool ready(void) const {return this->_ready;};
        // The device list changed: closed when the access of this device is gone
        inline void review(void) {if (this->_ready) (void)this->revoked_();};

        // ---------- Constructor --------- //
        Session(xmesh::compute::Services services, xmesh::compute::Channel channel, std::string address);
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// false once an admitted device is removed, banned or no longer trusted. `trusted`: it was, follows a trust given since
_nodiscard bool still_admitted(const std::optional<x::security::Device>& device, bool& trusted);

} // namespace end

#endif /* XMESH_SESSION_H */
