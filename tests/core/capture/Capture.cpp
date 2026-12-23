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
##  @file Capture.cpp

File Description:
##  Unit tests of the captures: folder, poses & capture file
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/capture/Capture.hpp"
#include "xmesh/core/capture/zip.hpp"
#include "tools/TempDir.hpp"
#include "tools/errors.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>
#include <map>

/* ------------------------------ Fixture ----------------------------- */
class CaptureTest: public ::testing::Test {
    protected:
        tests::tools::TempDir _folder;
        xmesh::capture::Capture _capture;

        void SetUp(void) override
        {
            this->_capture.folder = this->_folder / "capture";
            this->_capture.mode = xmesh::capture::Mode::Object;
            this->_capture.name = "cup";
            xmesh::capture::save_capture(this->_capture);
        };
};

/* ------------------------------ Capture ----------------------------- */
TEST_F(CaptureTest, SavedThenLoaded) {
    const xmesh::capture::Capture read = xmesh::capture::load_capture(this->_capture.folder);

    EXPECT_EQ(read.mode, xmesh::capture::Mode::Object);
    EXPECT_EQ(read.name, "cup");
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::capture::load_capture(this->_folder / "none");}), utils::exception::InternalCode::Read);
}

TEST_F(CaptureTest, ModeNames) {
    for (const xmesh::capture::Mode mode: {xmesh::capture::Mode::Object, xmesh::capture::Mode::Place,
            xmesh::capture::Mode::Import, xmesh::capture::Mode::Turntable})
        EXPECT_EQ(xmesh::capture::mode_named(xmesh::capture::mode_name(mode)), mode);
    EXPECT_EQ(tests::tools::code_of([] {(void)xmesh::capture::mode_named("video");}), utils::exception::InternalCode::InvalidArgument);
}

TEST_F(CaptureTest, ListsThePhotosOnly) {
    tests::tools::put(this->_capture.images() / "b.JPG", "b");
    tests::tools::put(this->_capture.images() / "a.png", "a");
    tests::tools::put(this->_capture.images() / "notes.txt", "n");
    EXPECT_EQ(xmesh::capture::list_images(this->_capture), (std::vector<std::string>{"a.png", "b.JPG"}));
}

TEST_F(CaptureTest, Poses) {
    EXPECT_TRUE(xmesh::capture::read_poses(this->_capture).empty());
    xmesh::capture::write_poses(this->_capture, {{"a.jpg", {1, 2, 3}}});

    const std::map<std::string, xmesh::geometry::Vec3> poses = xmesh::capture::read_poses(this->_capture);

    ASSERT_TRUE(poses.contains("a.jpg"));
    EXPECT_EQ(poses.at("a.jpg"), (xmesh::geometry::Vec3{1, 2, 3}));
}

/* --------------------------- Capture file --------------------------- */
TEST_F(CaptureTest, PackedThenUnpacked) {
    tests::tools::put(this->_capture.images() / "a.jpg", "photo");
    xmesh::capture::pack_capture(this->_capture, this->_folder / "cup.xcap");

    const xmesh::capture::Capture read = xmesh::capture::unpack_capture(this->_folder / "cup.xcap", this->_folder / "back");

    EXPECT_EQ(read.name, "cup");
    EXPECT_EQ(tests::tools::content(read.images() / "a.jpg"), "photo");
}

TEST_F(CaptureTest, ThePreviewOfTheWalkComesAlong) {
    tests::tools::put(this->_capture.images() / "a.jpg", "photo");
    tests::tools::put(this->_capture.folder / "preview.ply", "ply");
    xmesh::capture::pack_capture(this->_capture, this->_folder / "cup.xcap");

    const xmesh::capture::Capture read = xmesh::capture::unpack_capture(this->_folder / "cup.xcap", this->_folder / "back");

    EXPECT_EQ(tests::tools::content(read.folder / "preview.ply"), "ply");
}

TEST_F(CaptureTest, PackRefusals) {
    EXPECT_EQ(tests::tools::code_of([&] {xmesh::capture::pack_capture(this->_capture, this->_folder / "cup.xcap");}),
        utils::exception::InternalCode::Empty);
    tests::tools::put(this->_capture.images() / "a.jpg", "photo");
    tests::tools::put(this->_folder / "cup.xcap", "already there");
    EXPECT_EQ(tests::tools::code_of([&] {xmesh::capture::pack_capture(this->_capture, this->_folder / "cup.xcap");}),
        utils::exception::InternalCode::InvalidArgument);
    EXPECT_NO_THROW(xmesh::capture::pack_capture(this->_capture, this->_folder / "cup.xcap", true));
}

TEST_F(CaptureTest, UnpackTakesOnlyACapture) {
    tests::tools::put(this->_folder / "evil.sh", "#!/bin/sh");
    xmesh::capture::write_zip(this->_folder / "bad.xcap",
        {{"manifest.toml", this->_capture.folder / "manifest.toml"}, {"evil.sh", this->_folder / "evil.sh"}});

    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::capture::unpack_capture(this->_folder / "bad.xcap", this->_folder / "back");}),
        utils::exception::InternalCode::Codec);
    EXPECT_FALSE(std::filesystem::exists(this->_folder / "back"));

    tests::tools::put(this->_folder / "full" / "kept", "x");
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::capture::unpack_capture(this->_folder / "bad.xcap", this->_folder / "full");}),
        utils::exception::InternalCode::InvalidArgument);
    EXPECT_TRUE(std::filesystem::exists(this->_folder / "full" / "kept"));
}
