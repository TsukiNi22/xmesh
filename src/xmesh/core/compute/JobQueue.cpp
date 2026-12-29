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
##  @file JobQueue.cpp

File Description:
##  Queue persisted after each change of state, progress kept in memory
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/compute/JobQueue.hpp"
#include "xmesh/core/project/Project.hpp"
#include "x/security/crypto/random.hpp"
#include "x/app/settings/Document.hpp"
#include "x/app/paths/files.hpp"
#include <algorithm>
#include <utility>
#include <array>

[[noreturn]] static void refuse(const std::string& reason)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, reason);
}

static xmesh::compute::QueuedJob job_of(const x::app::Value& value)
{
    xmesh::compute::QueuedJob job;
    const auto state = std::find(xmesh::compute::STATE_NAMES.begin(), xmesh::compute::STATE_NAMES.end(), value.value("state", ""));

    job.id = value.value("id", "");
    job.owner = value.value("owner", "");
    job.upload = value.value("upload", "");
    job.name = value.value("name", "");
    if (state != xmesh::compute::STATE_NAMES.end()) job.state = static_cast<xmesh::compute::QueueState>(state - xmesh::compute::STATE_NAMES.begin());
    job.project = value.value("project", "");
    job.error = value.value("error", "");
    job.created = value.value("created", "");
    return job;
}

_nodiscard x::app::Value xmesh::compute::job_json(const xmesh::compute::QueuedJob& job)
{
    return {
        {"id", job.id},
        {"name", job.name},
        {"state", xmesh::compute::state_name(job.state)},
        {"step", job.step},
        {"done", job.done},
        {"total", job.total},
        {"project", job.project},
        {"error", job.error},
        {"created", job.created},
    };
}

_nodiscard std::vector<std::string> xmesh::compute::jobs_without_device(const std::vector<xmesh::compute::QueuedJob>& jobs,
    const std::vector<x::security::Device>& devices)
{
    std::vector<std::string> ids;

    for (const xmesh::compute::QueuedJob& job: jobs) {
        if (job.owner.empty()) continue;
        if (job.state != xmesh::compute::QueueState::Waiting && job.state != xmesh::compute::QueueState::Running) continue;
        if (std::none_of(devices.begin(), devices.end(),
            [&job](const x::security::Device& device) {return device.id == job.owner && !device.banned;}))
            ids.push_back(job.id);
    }
    return ids;
}

xmesh::compute::JobQueue::JobQueue(std::filesystem::path folder, xmesh::compute::Builder builder)
: _folder{std::move(folder)}, _builder{std::move(builder)}
{
    x::app::make_private_folder(this->_folder);
    x::app::make_private_folder(this->_folder / "captures");
    x::app::make_private_folder(this->_folder / "results");
    this->load_();
}

xmesh::compute::JobQueue::~JobQueue()
{
    this->stop();
}

void xmesh::compute::JobQueue::load_(void)
{
    x::app::Document document(this->_folder / "queue.json");

    if (!document.load()) return;
    for (const x::app::Value& value: document.values().value("jobs", x::app::Value::array())) {
        xmesh::compute::QueuedJob job = job_of(value);

        // Stopped while running: its build goes on from its checkpoint
        if (job.state == xmesh::compute::QueueState::Running) job.state = xmesh::compute::QueueState::Waiting;
        if (!job.id.empty()) this->_jobs.push_back(std::move(job));
    }
}

void xmesh::compute::JobQueue::save_(void) const
{
    x::app::Value jobs = x::app::Value::array();

    for (const xmesh::compute::QueuedJob& job: this->_jobs) {
        x::app::Value value = xmesh::compute::job_json(job);

        value["owner"] = job.owner;
        value["upload"] = job.upload;
        jobs.push_back(std::move(value));
    }
    x::app::write_file(this->_folder / "queue.json", x::app::Value{{"jobs", jobs}}.dump(1));
}

_nodiscard xmesh::compute::QueuedJob* xmesh::compute::JobQueue::find_(std::string_view id, std::string_view owner)
{
    for (xmesh::compute::QueuedJob& job: this->_jobs)
        if (job.id == id && (owner.empty() || job.owner == owner)) return &job;
    return nullptr;
}

void xmesh::compute::JobQueue::update_(const std::string& id, const std::function<void(xmesh::compute::QueuedJob&)>& change,
    const bool keep)
{
    std::optional<xmesh::compute::QueuedJob> changed;

    {
        const std::lock_guard lock(this->_lock);
        xmesh::compute::QueuedJob* job = this->find_(id, "");

        if (job == nullptr) return;
        change(*job);
        changed = *job;
        if (keep) this->save_();
    }
    if (this->_listener) this->_listener(*changed);
}

void xmesh::compute::JobQueue::start(void)
{
    if (this->_thread.joinable()) return;
    this->_thread = std::jthread([this](const std::stop_token& stop) {
        while (!stop.stop_requested()) {
            if (this->step(stop)) continue;

            std::unique_lock lock(this->_lock);

            (void)this->_wake.wait(lock, stop, [this]() {
                return std::any_of(this->_jobs.begin(), this->_jobs.end(),
                    [](const xmesh::compute::QueuedJob& job) {return job.state == xmesh::compute::QueueState::Waiting;});
            });
        }
    });
}

void xmesh::compute::JobQueue::stop(void)
{
    if (!this->_thread.joinable()) return;
    (void)this->_thread.request_stop();
    this->_thread.join();
}

bool xmesh::compute::JobQueue::step(const std::stop_token& stop)
{
    xmesh::compute::QueuedJob job;
    std::stop_source current;

    {
        const std::lock_guard lock(this->_lock);
        const auto it = std::find_if(this->_jobs.begin(), this->_jobs.end(),
            [](const xmesh::compute::QueuedJob& waiting) {return waiting.state == xmesh::compute::QueueState::Waiting;});

        if (it == this->_jobs.end() || stop.stop_requested()) return false;
        it->state = xmesh::compute::QueueState::Running;
        it->error.clear();
        job = *it;
        this->_running = job.id;
        this->_current = current;
        this->save_();
    }
    if (this->_listener) this->_listener(job);

    const std::stop_callback forward(stop, [&current]() {(void)current.request_stop();});
    std::string saved = job.project;
    const xmesh::compute::Progress progress = [this, &job, &saved](const std::uint64_t done, const std::uint64_t total,
        std::string_view step) {
        // The project is kept as soon as it exists: a stopped node goes on with it
        const bool named = saved != job.project;

        saved = job.project;
        this->update_(job.id, [&](xmesh::compute::QueuedJob& running) {
            running.project = job.project;
            running.done = done;
            running.total = total;
            running.step = step;
        }, named);
    };
    std::string error;
    bool built = false;

    try {
        const std::filesystem::path model = this->_builder(job, this->captureFile(job.id), progress, current.get_token());

        if (!current.stop_requested()) {
            std::filesystem::rename(model, this->resultFile(job.id));
            built = true;
        }
    } catch (const utils::exception::IException& exception) {
        error = exception.info();
    } catch (const std::exception& exception) {
        error = exception.what();
    }

    this->update_(job.id, [&](xmesh::compute::QueuedJob& finished) {
        finished.project = job.project;
        if (built) finished.state = xmesh::compute::QueueState::Done;
        // Stopped with the node: it waits again. Cancelled: said by cancel()
        else if (stop.stop_requested()) finished.state = xmesh::compute::QueueState::Waiting;
        else if (current.stop_requested()) finished.state = xmesh::compute::QueueState::Cancelled;
        else {
            finished.state = xmesh::compute::QueueState::Failed;
            finished.error = error;
        }
    });

    const std::lock_guard lock(this->_lock);

    this->_running.clear();
    return true;
}

_nodiscard xmesh::compute::QueuedJob xmesh::compute::JobQueue::submit(std::string_view owner, std::string_view name,
    const std::filesystem::path& capture, std::string_view upload)
{
    xmesh::compute::QueuedJob job;

    job.id = x::security::random_id();
    job.owner = owner;
    job.name = name;
    job.upload = upload;
    job.created = xmesh::project::timestamp();
    std::filesystem::rename(capture, this->captureFile(job.id));
    {
        const std::lock_guard lock(this->_lock);

        this->_jobs.push_back(job);
        this->save_();
    }
    this->_wake.notify_all();
    if (this->_listener) this->_listener(job);
    return job;
}

_nodiscard xmesh::compute::QueuedJob xmesh::compute::submit_upload(xmesh::compute::UploadStore& uploads,
    xmesh::compute::JobQueue& queue, std::string_view id, std::string_view owner)
{
    // The answer of a first call may have been lost: the client asks again
    for (const xmesh::compute::QueuedJob& job: queue.jobs(owner))
        if (!id.empty() && job.upload == id) return job;

    // `id` is checked by finish() before anything is written there. One name per upload: two may finish at once
    const std::filesystem::path staged = queue.captureFile("staged-" + std::string(id));
    const xmesh::compute::Upload upload = uploads.finish(id, owner, staged);

    return queue.submit(owner, upload.name, staged, upload.id);
}

_nodiscard std::vector<xmesh::compute::QueuedJob> xmesh::compute::JobQueue::jobs(std::string_view owner) const
{
    const std::lock_guard lock(this->_lock);
    std::vector<xmesh::compute::QueuedJob> jobs;

    for (const xmesh::compute::QueuedJob& job: this->_jobs)
        if (owner.empty() || job.owner == owner) jobs.push_back(job);
    return jobs;
}

_nodiscard std::optional<xmesh::compute::QueuedJob> xmesh::compute::JobQueue::find(std::string_view id, std::string_view owner) const
{
    for (const xmesh::compute::QueuedJob& job: this->jobs(owner))
        if (job.id == id) return job;
    return std::nullopt;
}

void xmesh::compute::JobQueue::cancel(std::string_view id, std::string_view owner)
{
    std::optional<xmesh::compute::QueuedJob> changed;

    {
        const std::lock_guard lock(this->_lock);
        xmesh::compute::QueuedJob* job = this->find_(id, owner);

        if (job == nullptr) refuse("unknown job");
        if (this->_running == job->id) {
            (void)this->_current.request_stop();
        } else if (job->state == xmesh::compute::QueueState::Waiting) {
            job->state = xmesh::compute::QueueState::Cancelled;
            changed = *job;
            this->save_();
        }
    }
    if (changed && this->_listener) this->_listener(*changed);
}

void xmesh::compute::JobQueue::remove(std::string_view id, std::string_view owner)
{
    const std::lock_guard lock(this->_lock);
    const xmesh::compute::QueuedJob* job = this->find_(id, owner);

    if (job == nullptr) refuse("unknown job");
    if (this->_running == job->id) refuse("the job is running: cancel it first");

    const std::string removed = job->id;
    std::error_code ignored;

    (void)std::filesystem::remove(this->captureFile(removed), ignored);
    (void)std::filesystem::remove(this->resultFile(removed), ignored);
    (void)std::filesystem::remove(this->logFile(removed), ignored);
    std::erase_if(this->_jobs, [&removed](const xmesh::compute::QueuedJob& other) {return other.id == removed;});
    this->save_();
}

_nodiscard std::filesystem::path xmesh::compute::JobQueue::result(std::string_view id, std::string_view owner) const
{
    const std::optional<xmesh::compute::QueuedJob> job = this->find(id, owner);

    if (!job) refuse("unknown job");
    if (job->state != xmesh::compute::QueueState::Done) refuse("the job is not done");
    return this->resultFile(job->id);
}

_nodiscard std::filesystem::path xmesh::compute::JobQueue::buildLog(std::string_view id, std::string_view owner) const
{
    const std::optional<xmesh::compute::QueuedJob> job = this->find(id, owner);

    if (!job) refuse("unknown job");
    if (!std::filesystem::is_regular_file(this->logFile(job->id))) refuse("no log yet");
    return this->logFile(job->id);
}
