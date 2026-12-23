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
##  @file import.hpp

File Description:
##  Fill a capture from photos, folders and videos taken elsewhere
\**************************************************************/

#ifndef XMESH_IMPORT_H
    #define XMESH_IMPORT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include "Capture.hpp"     // xmesh::capture::Capture
    #include <filesystem>      // std::filesystem::path
    #include <stop_token>      // std::stop_token
    #include <cstddef>         // std::size_t
    #include <string>          // std::string
    #include <vector>          // std::vector

namespace xmesh::capture { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct ImportReport {
    std::size_t added = 0;
    std::vector<std::string> skipped; // files that are not a photo or a video, with the reason
};

struct VideoOptions {
    std::string ffmpeg = "ffmpeg";
    double fps = 2.0; // frames kept per second of video
    std::stop_token stop;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard bool is_video(const std::filesystem::path& file);

// Copies: the sources are never changed. A folder gives its files, not its sub folders.
// Throws Read: missing source. Throws Process: ffmpeg is missing or failed
_nodiscard xmesh::capture::ImportReport import_media(const std::vector<std::filesystem::path>& sources,
    const xmesh::capture::Capture& capture, const xmesh::capture::VideoOptions& video = {});

} // namespace end

#endif /* XMESH_IMPORT_H */
