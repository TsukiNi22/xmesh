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
##  Copy photos under safe unique names, cut videos into frames with ffmpeg
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/capture/import.hpp"
#include "x/app/process/Command.hpp"
#include "x/app/text.hpp"
#include <algorithm>
#include <cctype>

_nodiscard bool xmesh::capture::is_video(const std::filesystem::path& file)
{
    const std::string extension = x::app::lower(file.extension().string());

    return extension == ".mp4" || extension == ".mov" || extension == ".mkv" || extension == ".webm" || extension == ".avi";
}

// The engines write the names in text files: no space, no accent
static std::string safe_stem(const std::filesystem::path& file)
{
    std::string stem = file.stem().string().substr(0, 80);

    for (char& c: stem)
        if (std::isalnum(static_cast<unsigned char>(c)) == 0 && c != '-' && c != '_') c = '_';
    return stem.empty() ? "photo" : stem;
}

static std::filesystem::path free_name(const std::filesystem::path& folder, const std::string& stem, const std::string& extension)
{
    std::filesystem::path name = folder / (stem + extension);

    for (std::size_t i = 2; std::filesystem::exists(name); ++i)
        name = folder / (stem + "-" + std::to_string(i) + extension);
    return name;
}

static std::size_t import_video(const std::filesystem::path& file, const xmesh::capture::Capture& capture,
    const xmesh::capture::VideoOptions& video)
{
    const std::size_t before = xmesh::capture::list_images(capture).size();
    // A prefix never used yet: ffmpeg would write over the frames of a video of the same name
    std::string prefix = safe_stem(file);

    for (std::size_t i = 2; std::filesystem::exists(capture.images() / (prefix + "_00001.jpg")); ++i)
        prefix = safe_stem(file) + "-" + std::to_string(i);

    x::app::Command ffmpeg(video.ffmpeg, {"-hide_banner", "-nostdin", "-loglevel", "error", "-i", file.string(),
        "-vf", "fps=" + std::to_string(video.fps), "-qscale:v", "2", (capture.images() / (prefix + "_%05d.jpg")).string()});
    std::string output;

    while (ffmpeg.read(output, std::chrono::milliseconds(200))) {
        if (video.stop.stop_requested()) {
            ffmpeg.kill();
            break;
        }
        if (output.size() > 4096) output.erase(0, output.size() - 4096); // only the last words matter
    }

    const int code = ffmpeg.wait();

    if (code != 0 && !video.stop.stop_requested())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "ffmpeg failed on " + file.string() + ": " + output);
    return xmesh::capture::list_images(capture).size() - before;
}

_nodiscard xmesh::capture::ImportReport xmesh::capture::import_media(const std::vector<std::filesystem::path>& sources,
    const xmesh::capture::Capture& capture, const xmesh::capture::VideoOptions& video)
{
    xmesh::capture::ImportReport report;
    std::vector<std::filesystem::path> files;

    for (const std::filesystem::path& source: sources) {
        if (std::filesystem::is_directory(source)) {
            std::vector<std::filesystem::path> content;

            for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(source))
                if (entry.is_regular_file()) content.push_back(entry.path());
            std::sort(content.begin(), content.end()); // the order of the shots, used by the sequential matching
            files.insert(files.end(), content.begin(), content.end());
        } else if (std::filesystem::is_regular_file(source)) {
            files.push_back(source);
        } else {
            throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no such file or folder: " + source.string());
        }
    }
    (void)std::filesystem::create_directories(capture.images());
    for (const std::filesystem::path& file: files) {
        if (video.stop.stop_requested()) break;
        if (xmesh::capture::is_photo(file)) {
            (void)std::filesystem::copy_file(file, free_name(capture.images(), safe_stem(file), x::app::lower(file.extension().string())));
            ++report.added;
        } else if (xmesh::capture::is_video(file)) {
            report.added += import_video(file, capture, video);
        } else {
            const std::string extension = x::app::lower(file.extension().string());
            const bool apple = extension == ".heic" || extension == ".heif";

            report.skipped.push_back(file.string() + (apple ? ": HEIC is not read, convert to JPEG" : ": not a photo or a video"));
        }
    }
    return report;
}
