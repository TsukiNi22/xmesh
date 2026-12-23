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
##  Video4Linux devices
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/platform/camera.hpp"
#include "x/app/paths/files.hpp"
#include <filesystem>
#include <algorithm>

static std::string first_line(const std::filesystem::path& file)
{
    const std::string text = x::app::read_file(file, 4096).value_or("");

    return text.substr(0, text.find('\n'));
}

_nodiscard std::vector<xmesh::platform::Camera> xmesh::platform::list_cameras(_unused const std::string& ffmpeg)
{
    std::vector<xmesh::platform::Camera> cameras;
    std::error_code error;

    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator("/sys/class/video4linux", error)) {
        const std::string node = entry.path().filename().string();

        // A camera also has metadata nodes: only the first one of a device takes pictures
        if (!node.starts_with("video") || first_line(entry.path() / "index") != "0") continue;
        cameras.push_back({"/dev/" + node, first_line(entry.path() / "name")});
    }
    std::sort(cameras.begin(), cameras.end(), [](const xmesh::platform::Camera& a, const xmesh::platform::Camera& b) {return a.device < b.device;});
    return cameras;
}

_nodiscard std::vector<std::string> xmesh::platform::camera_input(const std::string& device)
{
    return {"-f", "v4l2", "-i", device};
}
