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
##  @file file_piece.cpp

File Description:
##  Unit tests of read_piece
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/compute/file_piece.hpp"
#include "xmesh/core/compute/protocol.hpp"
#include "tools/TempDir.hpp"
#include "tools/errors.hpp"
#include <gtest/gtest.h>
#include <string>

/* ---------------------------- read_piece ---------------------------- */
TEST(FilePiece, ChunkByChunk) {
    const tests::tools::TempDir folder;
    const std::string data(xmesh::compute::CHUNK * 2 + 7, 'x');

    tests::tools::put(folder / "file", data);
    EXPECT_EQ(xmesh::compute::read_piece(folder / "file", 0).data.size(), xmesh::compute::CHUNK);
    EXPECT_EQ(xmesh::compute::read_piece(folder / "file", 0).size, data.size());
    EXPECT_EQ(xmesh::compute::read_piece(folder / "file", xmesh::compute::CHUNK * 2).data, "xxxxxxx");
}

TEST(FilePiece, EmptyAtTheEnd) {
    const tests::tools::TempDir folder;

    tests::tools::put(folder / "file", "abc");
    EXPECT_EQ(xmesh::compute::read_piece(folder / "file", 1).data, "bc");
    EXPECT_EQ(xmesh::compute::read_piece(folder / "file", 3).data, "");
    EXPECT_EQ(xmesh::compute::read_piece(folder / "file", 3).size, 3U);
}

TEST(FilePiece, Refusals) {
    const tests::tools::TempDir folder;

    tests::tools::put(folder / "file", "abc");
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::compute::read_piece(folder / "file", 4);}),
        utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::compute::read_piece(folder / "none", 0);}),
        utils::exception::InternalCode::Read);
}
