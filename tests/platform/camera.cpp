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
##  @file camera.cpp

File Description:
##  Unit tests of the input of a camera for ffmpeg
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/platform/camera.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------ camera ------------------------------ */
TEST(Camera, InputOfFfmpeg) {
    #ifdef _WIN32
        EXPECT_EQ(xmesh::platform::camera_input("Webcam"), (std::vector<std::string>{"-f", "dshow", "-i", "video=Webcam"}));
    #else
        EXPECT_EQ(xmesh::platform::camera_input("/dev/video0"), (std::vector<std::string>{"-f", "v4l2", "-i", "/dev/video0"}));
    #endif
}
