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
##  @file masks.cpp

File Description:
##  Unit tests of the masks & of the background of a capture
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/capture/masks.hpp"
#include "tools/TempDir.hpp"
#include "tools/errors.hpp"
#include <gtest/gtest.h>
#include <filesystem>

/* ------------------------------ Fixture ----------------------------- */
class MasksTest: public ::testing::Test {
    protected:
        tests::tools::TempDir _folder;
        xmesh::capture::Capture _capture;

        void SetUp(void) override
        {
            this->_capture.folder = this->_folder / "capture";
            xmesh::capture::save_capture(this->_capture);
        };
        void photo_(const std::string& name) {tests::tools::put(this->_capture.images() / name, "photo");};
        void mask_(const std::string& name)  {tests::tools::put(this->_capture.masks() / (name + ".png"), "mask");};
};

/* ---------------------------- Background ---------------------------- */
TEST_F(MasksTest, TheBackgroundReplacesTheFormerOne) {
    tests::tools::put(this->_folder / "a.JPG", "first");
    tests::tools::put(this->_folder / "b.png", "second");
    EXPECT_TRUE(this->_capture.background().empty());
    xmesh::capture::set_background(this->_capture, this->_folder / "a.JPG");
    EXPECT_EQ(this->_capture.background(), this->_capture.folder / "background.jpg");
    xmesh::capture::set_background(this->_capture, this->_folder / "b.png");
    EXPECT_EQ(this->_capture.background(), this->_capture.folder / "background.png");
    EXPECT_FALSE(std::filesystem::exists(this->_capture.folder / "background.jpg"));

    // Given itself, it stays
    xmesh::capture::set_background(this->_capture, this->_capture.background());
    EXPECT_EQ(tests::tools::content(this->_capture.background()), "second");
}

TEST_F(MasksTest, ABackgroundIsAPhotoThatExists) {
    tests::tools::put(this->_folder / "a.txt", "no");
    EXPECT_EQ(tests::tools::code_of([&] {xmesh::capture::set_background(this->_capture, this->_folder / "a.txt");}),
        utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(tests::tools::code_of([&] {xmesh::capture::set_background(this->_capture, this->_folder / "none.jpg");}),
        utils::exception::InternalCode::Read);
}

/* ------------------------------- Masks ------------------------------ */
TEST_F(MasksTest, AllMaskedNeedsOneMaskAPhoto) {
    EXPECT_FALSE(xmesh::capture::all_masked(this->_capture));
    this->photo_("0001.jpg");
    this->photo_("0002.jpg");
    this->mask_("0001.jpg");
    EXPECT_FALSE(xmesh::capture::all_masked(this->_capture));
    this->mask_("0002.jpg");
    EXPECT_TRUE(xmesh::capture::all_masked(this->_capture));

    // The masks already there are kept: no vision is needed
    EXPECT_EQ(xmesh::capture::make_masks(this->_capture), 0u);
}

TEST_F(MasksTest, APhotoThatCannotBeCutSaysSo) {
    this->photo_("0001.jpg"); // not an image: refused with OpenCV and without
    EXPECT_TRUE(tests::tools::code_of([&] {(void)xmesh::capture::make_masks(this->_capture);}).has_value());
}
