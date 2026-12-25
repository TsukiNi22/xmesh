/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author TsukiNi

File Name:
##  @file job.cpp

File Description:
##  Unit tests of the tasks of the app
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/project/job.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <memory>
#include <string>

/* -------------------------------- Job ------------------------------- */
TEST(Job, AFailureSaysWhy) {
    const std::unique_ptr<x::app::Job> job = xmesh::project::make_job("task", [](x::app::JobControl&) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no photo in this folder");
    });

    job->start();
    EXPECT_EQ(job->wait(), x::app::JobState::Failed);
    EXPECT_EQ(job->status().error, "no photo in this folder");
}

TEST(Job, AnotherErrorKeepsItsText) {
    const std::unique_ptr<x::app::Job> job = xmesh::project::make_job("task", [](x::app::JobControl&) {
        (void)std::filesystem::file_size("no-such-file");
    });

    job->start();
    EXPECT_EQ(job->wait(), x::app::JobState::Failed);
    EXPECT_NE(job->status().error.find("no-such-file"), std::string::npos);
}
