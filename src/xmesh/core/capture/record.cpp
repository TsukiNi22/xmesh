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
##  @file record.cpp

File Description:
##  ffmpeg reads the camera and writes one photo per interval
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/capture/record.hpp"
#include "x/app/process/Command.hpp"
#include <algorithm>
#include <fstream>
#include <format>

// A JPEG cut by the stop has no end marker
static bool complete(const std::filesystem::path& file)
{
    std::ifstream stream(file, std::ios::binary);
    char end[2] = {0, 0};

    if (!stream.seekg(-2, std::ios::end) || !stream.read(end, 2)) return false;
    return static_cast<unsigned char>(end[0]) == 0xFF && static_cast<unsigned char>(end[1]) == 0xD9;
}

std::size_t xmesh::capture::record(const xmesh::capture::Capture& capture, const xmesh::capture::RecordOptions& options,
    const std::function<void(const std::size_t taken)>& taken)
{
    std::size_t first = 1;
    std::size_t count = 0;
    std::vector<std::string> arguments = {"-hide_banner", "-nostdin", "-loglevel", "error"};

    (void)std::filesystem::create_directories(capture.images());
    // After the photos of an earlier recording
    while (std::filesystem::exists(capture.images() / std::format("cam-{:05}.jpg", first)))
        ++first;
    arguments.insert(arguments.end(), options.input.begin(), options.input.end());
    for (const std::string& argument: {std::string("-vf"), std::format("fps={}", 1.0 / std::max(options.interval, 0.1)),
            std::string("-frames:v"), std::to_string(options.count), std::string("-qscale:v"), std::string("2"),
            std::string("-start_number"), std::to_string(first), (capture.images() / "cam-%05d.jpg").string()})
        arguments.push_back(argument);

    x::app::Command ffmpeg(options.ffmpeg, arguments);
    std::string output;
    bool open = true;

    while (open) {
        open = ffmpeg.read(output, std::chrono::milliseconds(200));
        if (output.size() > 4096) output.erase(0, output.size() - 4096);
        while (std::filesystem::exists(capture.images() / std::format("cam-{:05}.jpg", first + count))) {
            ++count;
            if (taken) taken(count);
        }
        if (options.stop.stop_requested()) {
            ffmpeg.kill();
            break;
        }
    }

    const int code = ffmpeg.wait();

    if (count > 0) {
        const std::filesystem::path last = capture.images() / std::format("cam-{:05}.jpg", first + count - 1);

        if (!complete(last)) {
            (void)std::filesystem::remove(last);
            --count;
        }
    }
    if (code != 0 && !options.stop.stop_requested())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "the camera could not be read: " + output);
    return count;
}
