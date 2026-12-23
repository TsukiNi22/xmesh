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
##  @file record.hpp

File Description:
##  Photos taken by a camera of this computer, at a steady interval
\**************************************************************/

#ifndef XMESH_RECORD_H
    #define XMESH_RECORD_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include "Capture.hpp"     // xmesh::capture::Capture
    #include <functional>      // std::function
    #include <stop_token>      // std::stop_token
    #include <cstddef>         // std::size_t
    #include <string>          // std::string
    #include <vector>          // std::vector

namespace xmesh::capture { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct RecordOptions {
    std::string ffmpeg = "ffmpeg";
    std::vector<std::string> input; // of platform::camera_input()
    double interval = 1.0; // seconds between two photos
    std::size_t count = 40;
    std::stop_token stop;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Adds "cam-NNNNN.jpg" photos until `count` or a stop, `taken` is told how many there are.
// The caller shows that the camera is recording for as long as this runs. Returns the number added.
// Throws Process: ffmpeg is missing or the camera cannot be read
std::size_t record(const xmesh::capture::Capture& capture, const xmesh::capture::RecordOptions& options,
    const std::function<void(const std::size_t taken)>& taken = {});

} // namespace end

#endif /* XMESH_RECORD_H */
