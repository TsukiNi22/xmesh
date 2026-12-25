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
##  @file Pipeline.cpp

File Description:
##  Unit tests of the run of the steps: order, errors & resume
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/recon/Pipeline.hpp"
#include "xmesh/core/project/job.hpp"
#include "x/app/job/Job.hpp"
#include "tools/TempDir.hpp"
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <vector>

/* ------------------------------ Fixture ----------------------------- */
class PipelineTest: public ::testing::Test {
    protected:
        tests::tools::TempDir _folder;
        std::vector<std::string> _ran;
        std::string _failing; // step that answers 1
        std::string _silent; // step that writes nothing
        std::string _log;

        std::vector<xmesh::recon::Step> steps_(void) const
        {
            return {
                {"first", "one", {"a"}, this->_folder / "first.out", {this->_folder / "made"}, {}},
                {"second", "two", {"b"}, this->_folder / "second.out", {}, {}},
            };
        };

        x::app::JobStatus run_(const std::string& inputs = "photos")
        {
            const xmesh::recon::Runner runner = [this](const xmesh::recon::Step& step, const std::stop_token&, const xmesh::recon::Output& output) {
                this->_ran.push_back(step.name);
                output("said by " + step.name);
                if (step.name == this->_failing) return 1;
                if (step.name != this->_silent) tests::tools::put(step.output, "done");
                return 0;
            };
            const std::unique_ptr<x::app::Job> job = xmesh::project::make_job("test", [&](x::app::JobControl& control) {
                (void)xmesh::recon::run_steps(this->steps_(), inputs, control, [this](std::string_view text) {this->_log += text;}, runner);
            }, this->_folder / "checkpoint.json");

            job->run();
            return job->status();
        };
};

/* ----------------------------- run_steps ---------------------------- */
TEST_F(PipelineTest, RunsInOrder) {
    EXPECT_EQ(this->run_().state, x::app::JobState::Done);
    EXPECT_EQ(this->_ran, (std::vector<std::string>{"first", "second"}));
    EXPECT_TRUE(std::filesystem::is_directory(this->_folder / "made"));
    EXPECT_NE(this->_log.find("said by second"), std::string::npos);
}

TEST_F(PipelineTest, FailureStopsAndTellsWhy) {
    this->_failing = "first";

    const x::app::JobStatus status = this->run_();

    EXPECT_EQ(status.state, x::app::JobState::Failed);
    EXPECT_NE(status.error.find("first"), std::string::npos);
    EXPECT_EQ(this->_ran, (std::vector<std::string>{"first"}));
}

TEST_F(PipelineTest, MissingOutputIsAFailure) {
    this->_silent = "first";
    EXPECT_EQ(this->run_().state, x::app::JobState::Failed);
}

TEST_F(PipelineTest, ResumesAfterTheLastDoneStep) {
    this->_failing = "second";
    (void)this->run_();
    this->_failing.clear();
    this->_ran.clear();
    EXPECT_EQ(this->run_().state, x::app::JobState::Done);
    EXPECT_EQ(this->_ran, (std::vector<std::string>{"second"}));
}

TEST_F(PipelineTest, OtherInputsStartAgain) {
    this->_failing = "second";
    (void)this->run_();
    this->_failing.clear();
    this->_ran.clear();
    (void)this->run_("other photos");
    EXPECT_EQ(this->_ran, (std::vector<std::string>{"first", "second"}));
}
