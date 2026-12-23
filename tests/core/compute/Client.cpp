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
##  @file Client.cpp

File Description:
##  Unit tests of parse_target (the Client itself needs a node: tried by hand)
\**************************************************************/

#include "xmesh/core/compute/Client.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>

/* ---------------------------- parse_target -------------------------- */
TEST(ParseTarget, HostAndPort) {
    ASSERT_NE(xmesh::compute::parse_target("node.local"), std::nullopt);
    EXPECT_EQ(xmesh::compute::parse_target("node.local")->host, "node.local");
    EXPECT_EQ(xmesh::compute::parse_target("node.local")->port, xmesh::compute::DEFAULT_PORT);
    EXPECT_EQ(xmesh::compute::parse_target("192.0.2.1:1234")->port, 1234);
}

TEST(ParseTarget, Link) {
    std::string pin;

    for (int i = 0; i < 31; ++i)
        pin += "AB:";
    pin += "CD";

    const std::optional<xmesh::compute::Target> target = xmesh::compute::parse_target("xmesh://node:47290?fp=" + pin + "&code=K7F-29Q-XM4");

    ASSERT_NE(target, std::nullopt);
    EXPECT_EQ(target->host, "node");
    EXPECT_EQ(target->port, 47290);
    EXPECT_EQ(target->fingerprint.size(), 64U);
    EXPECT_EQ(target->fingerprint.substr(62), "cd");
    EXPECT_EQ(target->code, "K7F-29Q-XM4");
}

TEST(ParseTarget, Refused) {
    for (const char* text: {"", ":12", "node:0", "node:abc", "node:70000", "a b", "a/b", "user@node", "xmesh://node?fp=abc"})
        EXPECT_EQ(xmesh::compute::parse_target(text), std::nullopt) << text;
}
