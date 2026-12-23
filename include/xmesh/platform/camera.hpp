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
##  @file camera.hpp

File Description:
##  Cameras of this computer, as ffmpeg reads them
\**************************************************************/

#ifndef XMESH_CAMERA_H
    #define XMESH_CAMERA_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace xmesh::platform { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Camera {
    std::string device; // what camera_input() takes: "/dev/video0" or the DirectShow name
    std::string name;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Windows asks ffmpeg for the list, Linux reads it from the system
_nodiscard std::vector<xmesh::platform::Camera> list_cameras(const std::string& ffmpeg);
// Input arguments of ffmpeg for a device
_nodiscard std::vector<std::string> camera_input(const std::string& device);

} // namespace end

#endif /* XMESH_CAMERA_H */
