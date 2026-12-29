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
##  @file JobQueue.hpp

File Description:
##  Jobs of a compute node, one at a time, kept on the disk
\**************************************************************/

#ifndef XMESH_JOBQUEUE_H
    #define XMESH_JOBQUEUE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                       // _nodiscard
    #include "x/app/settings/access.hpp"             // x::app::Value
    #include "UploadStore.hpp"                       // xmesh::compute::UploadStore
    #include <x/security/pairing/DeviceRegistry.hpp> // x::security::Device
    #include <condition_variable>                    // std::condition_variable_any
    #include <string_view>                           // std::string_view
    #include <stop_token>                            // std::stop_token, std::stop_source
    #include <filesystem>                            // std::filesystem::path
    #include <functional>                            // std::function
    #include <optional>                              // std::optional
    #include <cstdint>                               // std::uint64_t
    #include <string>                                // std::string
    #include <thread>                                // std::jthread
    #include <vector>                                // std::vector
    #include <mutex>                                 // std::mutex
    #include <array>                                 // std::array

namespace xmesh::compute { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class QueueState {
    Waiting,
    Running,
    Done,
    Failed,
    Cancelled,
};

//----------------------------------------------------------------//
/* DEFINE */
inline constexpr std::array<std::string_view, 5> STATE_NAMES = {"waiting", "running", "done", "failed", "cancelled"}; // as QueueState

//----------------------------------------------------------------//
/* STRUCT */
struct QueuedJob {
    std::string id;
    std::string owner; // device that asked
    std::string name; // of the capture
    std::string upload; // it came from, so that finishing it again gives this job. Not sent to clients
    xmesh::compute::QueueState state = xmesh::compute::QueueState::Waiting;
    std::string step; // under way
    std::uint64_t done = 0;
    std::uint64_t total = 0; // 0: unknown
    std::string project; // built on this machine
    std::string error; // of a failed one
    std::string created; // local time
};

//----------------------------------------------------------------//
/* TYPEDEF */
using Progress = std::function<void(const std::uint64_t done, const std::uint64_t total, std::string_view step)>;
// Builds the capture and returns the model. `job.project` is empty on the first run: filled, then given back to a next one
using Builder = std::function<std::filesystem::path(xmesh::compute::QueuedJob& job, const std::filesystem::path& capture,
    const xmesh::compute::Progress& progress, const std::stop_token& stop)>;
using QueueListener = std::function<void(const xmesh::compute::QueuedJob&)>; // every change, from any thread

//----------------------------------------------------------------//
/* CLASS */
/*
 * <folder>/queue.json, captures/<id>.xcap, captures/<id>.log and results/<id>.glb. An interrupted job is run again at the
 * next start. An empty owner is this machine: it sees every job. Thread safe
*/
class JobQueue {
    private:
        std::filesystem::path _folder;
        xmesh::compute::Builder _builder;
        xmesh::compute::QueueListener _listener;
        std::vector<xmesh::compute::QueuedJob> _jobs; // oldest first
        mutable std::mutex _lock;
        std::condition_variable_any _wake;
        std::string _running; // id, empty: none
        std::stop_source _current; // of the running job
        std::jthread _thread;

        // ---------- Pre-Function -------- //
        void load_(void);
        void save_(void) const; // under the lock
        _nodiscard xmesh::compute::QueuedJob* find_(std::string_view id, std::string_view owner); // under the lock, nullptr
        void update_(const std::string& id, const std::function<void(xmesh::compute::QueuedJob&)>& change, const bool keep = true);

    public:
        // ---------- Pre-Function -------- //
        void start(void); // runs the waiting jobs in a thread
        void stop(void); // the running job waits again for the next start
        bool step(const std::stop_token& stop = {}); // runs the next waiting job here, false: none
        // The capture is moved into the queue. Throws Write
        _nodiscard xmesh::compute::QueuedJob submit(std::string_view owner, std::string_view name, const std::filesystem::path& capture,
            std::string_view upload = "");
        _nodiscard std::vector<xmesh::compute::QueuedJob> jobs(std::string_view owner = "") const;
        _nodiscard std::optional<xmesh::compute::QueuedJob> find(std::string_view id, std::string_view owner = "") const;
        void cancel(std::string_view id, std::string_view owner = ""); // throws InvalidArgument: unknown job
        // Its capture and model are deleted, the project stays. Throws InvalidArgument: unknown or running job
        void remove(std::string_view id, std::string_view owner = "");
        // Throws InvalidArgument: unknown job or not done
        _nodiscard std::filesystem::path result(std::string_view id, std::string_view owner = "") const;
        // Log of the build, also of a failed one. Throws InvalidArgument: unknown job or no log yet
        _nodiscard std::filesystem::path buildLog(std::string_view id, std::string_view owner = "") const;

        // ------------ Function ---------- //
        inline void setListener(xmesh::compute::QueueListener listener)                  {this->_listener = std::move(listener);}; // before start()
        _nodiscard inline std::filesystem::path captureFile(const std::string& id) const {return this->_folder / "captures" / (id + ".xcap");};
        _nodiscard inline std::filesystem::path resultFile(const std::string& id) const  {return this->_folder / "results" / (id + ".glb");};
        _nodiscard inline std::filesystem::path logFile(const std::string& id) const     {return this->_folder / "captures" / (id + ".log");};

        // ---------- Constructor --------- //
        JobQueue(std::filesystem::path folder, xmesh::compute::Builder builder); // throws Parser: damaged queue.json

        // ----------- Destructor --------- //
        ~JobQueue();
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard inline std::string_view state_name(const xmesh::compute::QueueState state) {return xmesh::compute::STATE_NAMES[static_cast<std::size_t>(state)];};
_nodiscard x::app::Value job_json(const xmesh::compute::QueuedJob& job); // without the owner and the upload
// Ids of the waiting and running jobs whose device is removed or banned. No owner: of this machine, kept
_nodiscard std::vector<std::string> jobs_without_device(const std::vector<xmesh::compute::QueuedJob>& jobs,
    const std::vector<x::security::Device>& devices);
// The complete upload becomes a waiting job. Asked again with the same id, gives that job. Throws InvalidArgument,
// Codec: see UploadStore::finish
_nodiscard xmesh::compute::QueuedJob submit_upload(xmesh::compute::UploadStore& uploads, xmesh::compute::JobQueue& queue,
    std::string_view id, std::string_view owner);

} // namespace end

#endif /* XMESH_JOBQUEUE_H */
