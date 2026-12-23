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
##  DirectShow devices, listed by ffmpeg
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/platform/camera.hpp"
#include "x/app/process/Command.hpp"
#include <sstream>

_nodiscard std::vector<xmesh::platform::Camera> xmesh::platform::list_cameras(const std::string& ffmpeg)
{
    std::vector<xmesh::platform::Camera> cameras;
    // ffmpeg ends with an error after the list: the code is not looked at
    const x::app::CommandResult result = x::app::run_command(ffmpeg, {"-hide_banner", "-list_devices", "true", "-f", "dshow", "-i", "dummy"});
    std::istringstream lines(result.output);
    std::string line;

    // Lines like: [dshow @ 000..] "Integrated Camera" (video)
    while (std::getline(lines, line)) {
        const std::size_t end = line.rfind("\" (video)");

        if (end == std::string::npos || end == 0) continue;

        const std::size_t start = line.rfind('"', end - 1);

        if (start == std::string::npos) continue;

        const std::string name = line.substr(start + 1, end - start - 1);

        cameras.push_back({name, name});
    }
    return cameras;
}

_nodiscard std::vector<std::string> xmesh::platform::camera_input(const std::string& device)
{
    return {"-f", "dshow", "-i", "video=" + device};
}
