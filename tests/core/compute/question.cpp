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
#include <optional>
#include <vector>

/* ------------------------------ question ---------------------------- */
TEST(Question, OnlyATypedYesAccepts) {
    EXPECT_EQ(xmesh::compute::answer_of(true), xmesh::compute::Answer::Yes);
    EXPECT_EQ(xmesh::compute::answer_of(false), xmesh::compute::Answer::No);
    EXPECT_EQ(xmesh::compute::answer_of(std::nullopt), xmesh::compute::Answer::Silent);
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
