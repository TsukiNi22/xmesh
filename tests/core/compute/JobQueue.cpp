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
##  Unit tests of the JobQueue, with a builder that runs no engine
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/compute/JobQueue.hpp"
#include "tools/TempDir.hpp"
#include "tools/errors.hpp"
#include <gtest/gtest.h>
#include <functional>
#include <stop_token>
#include <string>
#include <vector>
#include <tuple>

/* ------------------------------ Fixture ----------------------------- */
class JobQueueTest: public ::testing::Test {
    protected:
        tests::tools::TempDir _folder;
        std::function<void(const xmesh::compute::QueuedJob&)> _during; // inside the build

        xmesh::compute::Builder builder_(void)
        {
            return [this](xmesh::compute::QueuedJob& job, const std::filesystem::path&, const xmesh::compute::Progress& progress,
                       const std::stop_token&) {
                const std::filesystem::path model = this->_folder / (job.id + ".tmp.glb");

                job.project = "project-" + job.name;
                progress(1, 2, "sparse");
                if (this->_during) this->_during(job);
                tests::tools::put(model, "model of " + job.name);
                return model;
            };
        };

        xmesh::compute::QueuedJob submit_(xmesh::compute::JobQueue& queue, const std::string& owner, const std::string& name)
        {
            const std::filesystem::path capture = this->_folder / "capture.xcap";

            tests::tools::put(capture, name);
            return queue.submit(owner, name, capture);
        };
};

/* ----------------------------- JobQueue ----------------------------- */
TEST(JobQueue, JobsWithoutDevice) {
    using State = xmesh::compute::QueueState;
    std::vector<x::security::Device> devices(2);
    std::vector<xmesh::compute::QueuedJob> jobs;

    devices[0].id = "kept";
    devices[1].id = "banned";
    devices[1].banned = true;
    for (const auto &[id, owner, state]: std::vector<std::tuple<std::string, std::string, State>>{
        {"a", "kept", State::Waiting}, {"b", "banned", State::Waiting}, {"c", "removed", State::Running},
        {"d", "removed", State::Done}, {"e", "", State::Waiting},
    }) {
        xmesh::compute::QueuedJob& job = jobs.emplace_back();

        job.id = id;
        job.owner = owner;
        job.state = state;
    }

    EXPECT_EQ(xmesh::compute::jobs_without_device(jobs, devices), (std::vector<std::string>{"b", "c"}));
}

TEST_F(JobQueueTest, BuiltInTurn) {
    xmesh::compute::JobQueue queue(this->_folder / "queue", this->builder_());
    std::vector<std::string> states;

    queue.setListener([&states](const xmesh::compute::QueuedJob& job) {states.emplace_back(xmesh::compute::state_name(job.state));});

    const xmesh::compute::QueuedJob first = this->submit_(queue, "phone", "a");
    const xmesh::compute::QueuedJob second = this->submit_(queue, "tablet", "b");

    EXPECT_EQ(queue.jobs().size(), 2U);
    EXPECT_EQ(queue.jobs("phone").size(), 1U);
    EXPECT_EQ(queue.find(second.id, "phone"), std::nullopt);
    EXPECT_TRUE(queue.step());
    EXPECT_EQ(queue.find(first.id)->state, xmesh::compute::QueueState::Done);
    EXPECT_EQ(queue.find(first.id)->project, "project-a");
    EXPECT_EQ(queue.find(second.id)->state, xmesh::compute::QueueState::Waiting);
    EXPECT_EQ(tests::tools::content(queue.result(first.id, "phone")), "model of a");
    EXPECT_TRUE(queue.step());
    EXPECT_FALSE(queue.step());
    EXPECT_EQ(states.back(), "done");
}

TEST_F(JobQueueTest, FailureKeepsItsReason) {
    xmesh::compute::JobQueue queue(this->_folder / "queue", this->builder_());

    this->_during = [](const xmesh::compute::QueuedJob&) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "too few images");
    };

    const xmesh::compute::QueuedJob job = this->submit_(queue, "phone", "a");

    EXPECT_TRUE(queue.step());
    EXPECT_EQ(queue.find(job.id)->state, xmesh::compute::QueueState::Failed);
    EXPECT_EQ(queue.find(job.id)->error, "too few images");
    EXPECT_EQ(tests::tools::code_of([&] {(void)queue.result(job.id);}), utils::exception::InternalCode::InvalidArgument);
}

TEST_F(JobQueueTest, Cancelled) {
    xmesh::compute::JobQueue queue(this->_folder / "queue", this->builder_());
    const xmesh::compute::QueuedJob first = this->submit_(queue, "phone", "a");
    const xmesh::compute::QueuedJob second = this->submit_(queue, "phone", "b");

    queue.cancel(second.id, "phone");
    EXPECT_EQ(queue.find(second.id)->state, xmesh::compute::QueueState::Cancelled);
    this->_during = [&queue](const xmesh::compute::QueuedJob& job) {queue.cancel(job.id);};
    EXPECT_TRUE(queue.step());
    EXPECT_EQ(queue.find(first.id)->state, xmesh::compute::QueueState::Cancelled);
    EXPECT_FALSE(queue.step());
}

TEST_F(JobQueueTest, StoppedWithTheNodeItWaitsAgain) {
    xmesh::compute::JobQueue queue(this->_folder / "queue", this->builder_());
    const xmesh::compute::QueuedJob job = this->submit_(queue, "phone", "a");
    std::stop_source node;

    this->_during = [&node](const xmesh::compute::QueuedJob&) {(void)node.request_stop();};
    EXPECT_TRUE(queue.step(node.get_token()));
    EXPECT_EQ(queue.find(job.id)->state, xmesh::compute::QueueState::Waiting);
    EXPECT_EQ(queue.find(job.id)->project, "project-a");
}

TEST_F(JobQueueTest, KeptOnTheDisk) {
    std::string id;

    {
        xmesh::compute::JobQueue queue(this->_folder / "queue", this->builder_());

        id = this->submit_(queue, "phone", "a").id;
    }

    xmesh::compute::JobQueue again(this->_folder / "queue", this->builder_());

    ASSERT_NE(again.find(id, "phone"), std::nullopt);
    EXPECT_EQ(again.find(id)->state, xmesh::compute::QueueState::Waiting);
    EXPECT_EQ(tests::tools::content(again.captureFile(id)), "a");
}

TEST_F(JobQueueTest, DamagedFileIsRefused) {
    tests::tools::put(this->_folder / "queue" / "queue.json", "{");
    EXPECT_EQ(tests::tools::code_of([&] {xmesh::compute::JobQueue queue(this->_folder / "queue", this->builder_());}),
        utils::exception::InternalCode::Parser);
}

TEST_F(JobQueueTest, Removed) {
    xmesh::compute::JobQueue queue(this->_folder / "queue", this->builder_());
    const xmesh::compute::QueuedJob job = this->submit_(queue, "phone", "a");
    const utils::exception::InternalCode refused = utils::exception::InternalCode::InvalidArgument;

    EXPECT_EQ(tests::tools::code_of([&] {queue.remove(job.id, "tablet");}), refused);
    EXPECT_EQ(tests::tools::code_of([&] {queue.cancel("none");}), refused);
    EXPECT_EQ(tests::tools::code_of([&] {(void)queue.buildLog(job.id);}), refused);
    tests::tools::put(queue.logFile(job.id), "log");
    EXPECT_EQ(tests::tools::content(queue.buildLog(job.id, "phone")), "log");
    EXPECT_TRUE(queue.step());
    queue.remove(job.id, "phone");
    EXPECT_TRUE(queue.jobs().empty());
    EXPECT_FALSE(std::filesystem::exists(queue.captureFile(job.id)));
    EXPECT_FALSE(std::filesystem::exists(queue.resultFile(job.id)));
    EXPECT_FALSE(std::filesystem::exists(queue.logFile(job.id)));
}

TEST_F(JobQueueTest, RunningOneCannotBeRemoved) {
    xmesh::compute::JobQueue queue(this->_folder / "queue", this->builder_());
    const xmesh::compute::QueuedJob job = this->submit_(queue, "phone", "a");
    std::optional<utils::exception::InternalCode> code;

    this->_during = [&](const xmesh::compute::QueuedJob&) {code = tests::tools::code_of([&] {queue.remove(job.id);});};
    EXPECT_TRUE(queue.step());
    EXPECT_EQ(code, utils::exception::InternalCode::InvalidArgument);
}

TEST_F(JobQueueTest, SubmittedFromAnUpload) {
    xmesh::compute::UploadStore uploads(this->_folder / "uploads");
    xmesh::compute::JobQueue queue(this->_folder / "queue", this->builder_());
    const xmesh::compute::Upload upload = uploads.begin("phone", "a cup", 3);

    (void)uploads.write(upload.id, "phone", 0, "abc");

    const xmesh::compute::QueuedJob job = xmesh::compute::submit_upload(uploads, queue, upload.id, "phone");

    EXPECT_EQ(job.name, "a-cup");
    EXPECT_EQ(job.owner, "phone");
    EXPECT_EQ(tests::tools::content(queue.captureFile(job.id)), "abc");
    EXPECT_FALSE(xmesh::compute::job_json(job).contains("owner"));
}
