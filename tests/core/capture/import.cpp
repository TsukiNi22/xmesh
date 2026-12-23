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
##  @file import.cpp

File Description:
##  Unit tests of the import of photos & videos
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/capture/import.hpp"
#include "tools/TempDir.hpp"
#include "tools/errors.hpp"
#include <gtest/gtest.h>
#include <vector>
#include <string>

/* ------------------------------ import ------------------------------ */
TEST(Import, VideoExtensions) {
    EXPECT_TRUE(xmesh::capture::is_video("walk.MP4"));
    EXPECT_TRUE(xmesh::capture::is_video("walk.mkv"));
    EXPECT_FALSE(xmesh::capture::is_video("photo.jpg"));
}

TEST(Import, CopiesAFolderUnderSafeNames) {
    const tests::tools::TempDir folder;
    xmesh::capture::Capture capture;

    capture.folder = folder / "capture";
    tests::tools::put(folder / "in" / "my photo.JPG", "1");
    tests::tools::put(folder / "in" / "shot.HEIC", "2");
    tests::tools::put(folder / "more" / "my photo.jpg", "3");

    const xmesh::capture::ImportReport report = xmesh::capture::import_media({folder / "in", folder / "more" / "my photo.jpg"}, capture);

    EXPECT_EQ(report.added, 2u);
    ASSERT_EQ(report.skipped.size(), 1u);
    EXPECT_NE(report.skipped[0].find("HEIC"), std::string::npos);
    EXPECT_EQ(xmesh::capture::list_images(capture), (std::vector<std::string>{"my_photo-2.jpg", "my_photo.jpg"}));
    EXPECT_TRUE(std::filesystem::exists(folder / "in" / "my photo.JPG"));
}

TEST(Import, Errors) {
    const tests::tools::TempDir folder;
    xmesh::capture::Capture capture;
    xmesh::capture::VideoOptions video;

    capture.folder = folder / "capture";
    video.ffmpeg = (folder / "no-ffmpeg").string();
    tests::tools::put(folder / "walk.mp4", "not a video");
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::capture::import_media({folder / "none"}, capture);}), utils::exception::InternalCode::Read);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::capture::import_media({folder / "walk.mp4"}, capture, video);}),
        utils::exception::InternalCode::Process);
}
