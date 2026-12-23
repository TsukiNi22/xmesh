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
##  @file Worker.cpp

File Description:
##  Unit tests of the Worker & the Backlog
\**************************************************************/

#include "xmesh/core/compute/Worker.hpp"
#include <gtest/gtest.h>
#include <thread>
#include <vector>

/* ------------------------------ Backlog ----------------------------- */
TEST(Backlog, BoundedUntilDone) {
    xmesh::compute::Backlog backlog(10);

    EXPECT_TRUE(backlog.add(6));
    EXPECT_FALSE(backlog.add(5));
    EXPECT_EQ(backlog.bytes(), 6U);
    EXPECT_TRUE(backlog.add(4));
    EXPECT_FALSE(backlog.add(1));
    backlog.done(6);
    EXPECT_TRUE(backlog.add(1));
    EXPECT_EQ(backlog.bytes(), 5U);
}

TEST(Backlog, LargerThanTheLimit) {
    xmesh::compute::Backlog backlog(10);

    EXPECT_FALSE(backlog.add(11));
    EXPECT_EQ(backlog.bytes(), 0U);
}

/* ------------------------------ Worker ------------------------------ */
TEST(Worker, InTheOrderPostedOffTheCaller) {
    xmesh::compute::Worker worker;
    std::vector<int> order;
    std::thread::id thread;

    for (int i = 0; i < 100; ++i)
        worker.post([&order, &thread, i] {
            order.push_back(i);
            thread = std::this_thread::get_id();
        });
    worker.wait();
    ASSERT_EQ(order.size(), 100U);
    for (int i = 0; i < 100; ++i)
        EXPECT_EQ(order[static_cast<std::size_t>(i)], i);
    EXPECT_NE(thread, std::this_thread::get_id());
}

TEST(Worker, WaitWithNothingPosted) {
    xmesh::compute::Worker worker;

    worker.wait();
    SUCCEED();
}

TEST(Worker, DestructorRunsWhatIsLeft) {
    int done = 0;

    {
        xmesh::compute::Worker worker;

        for (int i = 0; i < 100; ++i)
            worker.post([&done] {++done;});
    }
    EXPECT_EQ(done, 100);
}
