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
##  @file Tokens.cpp

File Description:
##  Unit tests of the Tokens
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/compute/Tokens.hpp"
#include <gtest/gtest.h>
#include <chrono>
#include <string>

/* ------------------------------ Tokens ----------------------------- */
TEST(Tokens, IssuedForADevice) {
    xmesh::compute::Tokens tokens;
    const std::string first = tokens.issue("phone");
    const std::string second = tokens.issue("phone");

    EXPECT_NE(first, second);
    EXPECT_EQ(tokens.device(first), "phone");
    EXPECT_EQ(tokens.device(second), "phone");
    EXPECT_EQ(tokens.device("none"), std::nullopt);
    EXPECT_EQ(tokens.device(""), std::nullopt);
}

TEST(Tokens, Revoked) {
    xmesh::compute::Tokens tokens;
    const std::string phone = tokens.issue("phone");
    const std::string tablet = tokens.issue("tablet");

    tokens.revoke("phone");
    EXPECT_EQ(tokens.device(phone), std::nullopt);
    EXPECT_EQ(tokens.device(tablet), "tablet");
}

TEST(Tokens, Expired) {
    std::chrono::steady_clock::time_point now{};
    xmesh::compute::Tokens tokens(std::chrono::seconds(60), [&now] {return now;});
    const std::string token = tokens.issue("phone");

    now += std::chrono::seconds(59);
    EXPECT_EQ(tokens.device(token), "phone");
    now += std::chrono::seconds(2);
    EXPECT_EQ(tokens.device(token), std::nullopt);
}
