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
##  @file Sha256.cpp

File Description:
##  Unit tests of the Sha256
\**************************************************************/

#include "xmesh/core/compute/Sha256.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/security/crypto/hash.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <string>

/* ------------------------------ Sha256 ------------------------------ */
TEST(Sha256, NothingFed) {
    EXPECT_EQ(xmesh::compute::Sha256{}.hex(), x::security::to_hex(x::security::sha256("")));
}

TEST(Sha256, PiecesAsTheWhole) {
    xmesh::compute::Sha256 digest;
    std::string data;

    for (std::size_t i = 0; i < 1000; ++i)
        data += static_cast<char>(i % 256);
    for (std::size_t i = 0; i < data.size(); i += 33)
        digest.update(std::string_view(data).substr(i, std::min<std::size_t>(33, data.size() - i)));
    EXPECT_EQ(digest.hex(), x::security::to_hex(x::security::sha256(data)));
}

TEST(Sha256, GoesOnAfterHex) {
    xmesh::compute::Sha256 digest;

    digest.update("abc");
    EXPECT_EQ(digest.hex(), x::security::to_hex(x::security::sha256("abc")));
    digest.update("def");
    EXPECT_EQ(digest.hex(), x::security::to_hex(x::security::sha256("abcdef")));
}
