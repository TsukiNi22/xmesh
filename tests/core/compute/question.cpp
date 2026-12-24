/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file question.cpp

File Description:
##  Unit tests of the y/N of a new device and of the Gate: yes, no, silence, no one to ask, a second device
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/compute/question.hpp"
#include <gtest/gtest.h>
#include <functional>
#include <chrono>
#include <string>
#include <thread>
#include <vector>

using namespace std::chrono_literals;

// The answer to what is typed at once, then nothing more
static xmesh::compute::Answer typing(const std::string& keys, const std::chrono::milliseconds limit = 5s, std::string* echoed = nullptr)
{
    std::string left = keys;

    return xmesh::compute::read_answer(
        [&left](std::string& out, const std::chrono::milliseconds wait) {
            if (left.empty()) std::this_thread::sleep_for(wait);
            out += left;
            left.clear();
            return true;
        },
        [echoed](std::string_view bytes) {if (echoed) *echoed += bytes;},
        limit, {});
}

/* ------------------------------ question ---------------------------- */
TEST(Question, OnlyYesAccepts) {
    EXPECT_EQ(typing("y\r"), xmesh::compute::Answer::Yes);
    EXPECT_EQ(typing("YES\n"), xmesh::compute::Answer::Yes);
    EXPECT_EQ(typing("n\r"), xmesh::compute::Answer::No);
    EXPECT_EQ(typing("yeah\r"), xmesh::compute::Answer::No);
}

TEST(Question, EnterAloneRefuses) {
    EXPECT_EQ(typing("\r"), xmesh::compute::Answer::No);
}

TEST(Question, TheLineCanBeCorrected) {
    std::string echoed;

    EXPECT_EQ(typing("n\x7Fy\r", 5s, &echoed), xmesh::compute::Answer::Yes);
    EXPECT_EQ(echoed, "n\b \by");
}

TEST(Question, SilenceRefuses) {
    EXPECT_EQ(typing("", 50ms), xmesh::compute::Answer::Silent);
    EXPECT_EQ(typing("y", 50ms), xmesh::compute::Answer::Silent); // no Enter
}

TEST(Question, TheEndOfTheInputRefuses) {
    const xmesh::compute::Answer answer = xmesh::compute::read_answer(
        [](std::string&, const std::chrono::milliseconds) {return false;}, [](std::string_view) {}, 5s, {});

    EXPECT_EQ(answer, xmesh::compute::Answer::No);
}

TEST(Question, AStopRefuses) {
    std::stop_source source;

    (void)source.request_stop();

    const xmesh::compute::Answer answer = xmesh::compute::read_answer(
        [](std::string& out, const std::chrono::milliseconds) {out += "y\r"; return true;}, [](std::string_view) {}, 5s,
        source.get_token());

    EXPECT_EQ(answer, xmesh::compute::Answer::No);
}

/* -------------------------------- Gate ------------------------------ */
TEST(Gate, NoOneToAsk) {
    xmesh::compute::Gate gate{{}};
    std::vector<xmesh::compute::Answer> given;

    gate.ask({}, [&given](const xmesh::compute::Answer answer) {given.push_back(answer);});
    EXPECT_EQ(given, std::vector<xmesh::compute::Answer>{xmesh::compute::Answer::Nobody});
}

TEST(Gate, ASecondDeviceIsRefusedWhileTheFirstWaits) {
    std::vector<std::function<void(const xmesh::compute::Answer)>> asked;
    std::vector<xmesh::compute::Answer> first;
    std::vector<xmesh::compute::Answer> second;
    xmesh::compute::Gate gate{[&asked](const x::security::Device&, std::function<void(const xmesh::compute::Answer)> answer) {
        asked.push_back(std::move(answer));
    }};

    gate.ask({}, [&first](const xmesh::compute::Answer answer) {first.push_back(answer);});
    gate.ask({}, [&second](const xmesh::compute::Answer answer) {second.push_back(answer);});
    ASSERT_EQ(asked.size(), 1U);
    EXPECT_TRUE(first.empty());
    EXPECT_EQ(second, std::vector<xmesh::compute::Answer>{xmesh::compute::Answer::Busy});

    asked[0](xmesh::compute::Answer::Yes);
    EXPECT_EQ(first, std::vector<xmesh::compute::Answer>{xmesh::compute::Answer::Yes});
    gate.ask({}, [&second](const xmesh::compute::Answer answer) {second.push_back(answer);});
    EXPECT_EQ(asked.size(), 2U); // asked again once answered
}

TEST(Gate, EveryRefusalSaysWhy) {
    EXPECT_TRUE(xmesh::compute::refusal(xmesh::compute::Answer::Yes).empty());
    for (const xmesh::compute::Answer answer: {xmesh::compute::Answer::No, xmesh::compute::Answer::Silent,
            xmesh::compute::Answer::Busy, xmesh::compute::Answer::Nobody})
        EXPECT_FALSE(xmesh::compute::refusal(answer).empty());
}
