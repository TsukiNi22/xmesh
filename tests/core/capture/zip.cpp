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
##  @file zip.cpp

File Description:
##  Unit tests of the stored zip archives of the captures
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/capture/zip.hpp"
#include "tools/TempDir.hpp"
#include "tools/errors.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------- zip -------------------------------- */
TEST(Zip, StandardCrc32) {
    EXPECT_EQ(xmesh::capture::crc32("123456789"), 0xCBF43926u);
    EXPECT_EQ(xmesh::capture::crc32("6789", xmesh::capture::crc32("12345")), 0xCBF43926u);
}

TEST(Zip, SafeNames) {
    EXPECT_TRUE(xmesh::capture::safe_name("images/a b.jpg"));
    for (const char* name: {"", "/etc/passwd", "../x", "images/../x", "a//b", "a\\b", "c:x", "./a", "a\nb"})
        EXPECT_FALSE(xmesh::capture::safe_name(name)) << name;
    EXPECT_FALSE(xmesh::capture::safe_name(std::string(256, 'a')));
}

TEST(Zip, RoundTrip) {
    const tests::tools::TempDir folder;

    tests::tools::put(folder / "a.txt", "first");
    tests::tools::put(folder / "b.txt", "");
    xmesh::capture::write_zip(folder / "out.zip", {{"one/a.txt", folder / "a.txt"}, {"b.txt", folder / "b.txt"}});

    const std::vector<xmesh::capture::ZipEntry> entries = xmesh::capture::read_zip(folder / "out.zip");

    ASSERT_EQ(entries.size(), 2u);
    EXPECT_EQ(entries[0].name, "one/a.txt");
    EXPECT_EQ(entries[0].size, 5u);
    EXPECT_EQ(entries[1].size, 0u);
    xmesh::capture::extract_zip(folder / "out.zip", entries[0], folder / "back.txt");
    EXPECT_EQ(tests::tools::content(folder / "back.txt"), "first");
}

TEST(Zip, NothingLeftAfterAFailure) {
    const tests::tools::TempDir folder;

    EXPECT_EQ(tests::tools::code_of([&] {xmesh::capture::write_zip(folder / "out.zip", {{"a", folder / "none"}});}),
        utils::exception::InternalCode::Read);
    EXPECT_FALSE(std::filesystem::exists(folder / "out.zip"));
    tests::tools::put(folder / "a.txt", "x");
    EXPECT_EQ(tests::tools::code_of([&] {xmesh::capture::write_zip(folder / "out.zip", {{"../a", folder / "a.txt"}});}),
        utils::exception::InternalCode::Codec);
    EXPECT_FALSE(std::filesystem::exists(folder / "out.zip"));
}

TEST(Zip, DamagedContentIsRefused) {
    const tests::tools::TempDir folder;

    tests::tools::put(folder / "a.txt", "UNIQUEMARK");
    xmesh::capture::write_zip(folder / "out.zip", {{"a.txt", folder / "a.txt"}});

    std::string archive = tests::tools::content(folder / "out.zip");

    archive[archive.find("UNIQUEMARK")] = 'X';
    tests::tools::put(folder / "out.zip", archive);

    const std::vector<xmesh::capture::ZipEntry> entries = xmesh::capture::read_zip(folder / "out.zip");

    ASSERT_EQ(entries.size(), 1u);
    EXPECT_EQ(tests::tools::code_of([&] {xmesh::capture::extract_zip(folder / "out.zip", entries[0], folder / "back.txt");}),
        utils::exception::InternalCode::Codec);
    EXPECT_FALSE(std::filesystem::exists(folder / "back.txt"));
}

TEST(Zip, EntriesSharingTheirContentAreRefused) {
    const tests::tools::TempDir folder;

    tests::tools::put(folder / "a.txt", std::string(1000, 'x'));
    tests::tools::put(folder / "b.txt", "");
    xmesh::capture::write_zip(folder / "out.zip", {{"a.txt", folder / "a.txt"}, {"b.txt", folder / "b.txt"}});

    std::string archive = tests::tools::content(folder / "out.zip");
    const std::size_t first = archive.find("PK\x01\x02");
    const std::size_t second = archive.find("PK\x01\x02", first + 4);

    ASSERT_NE(second, std::string::npos);
    archive.replace(second + 16, 12, archive, first + 16, 12); // crc and both sizes
    archive.replace(second + 42, 4, archive, first + 42, 4); // where the content is
    tests::tools::put(folder / "out.zip", archive);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::capture::read_zip(folder / "out.zip");}), utils::exception::InternalCode::Codec);
}

TEST(Zip, NotAnArchive) {
    const tests::tools::TempDir folder;

    tests::tools::put(folder / "no.zip", "this is not an archive at all, only some text");
    EXPECT_TRUE(tests::tools::code_of([&] {(void)xmesh::capture::read_zip(folder / "no.zip");}).has_value());
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::capture::read_zip(folder / "none.zip");}), utils::exception::InternalCode::Read);
}
