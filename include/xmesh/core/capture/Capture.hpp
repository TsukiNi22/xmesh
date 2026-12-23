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
##  @file Capture.hpp

File Description:
##  A capture: the folder of photos of one scan, and the .xcap file carrying it
\**************************************************************/

#ifndef XMESH_CAPTURE_H
    #define XMESH_CAPTURE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>        // _nodiscard
    #include "../geometry/Vector.hpp" // xmesh::geometry::Vec3
    #include <string_view>            // std::string_view
    #include <filesystem>             // std::filesystem::path
    #include <string>                 // std::string
    #include <vector>                 // std::vector
    #include <map>                    // std::map

namespace xmesh::capture { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Mode {
    Object, // turning around an object
    Place, // walking through a room
    Import, // photos or a video taken elsewhere
    Turntable, // fixed phone, the object turns: needs masks
};

//----------------------------------------------------------------//
/* STRUCT */
struct Capture {
    std::filesystem::path folder;
    xmesh::capture::Mode mode = xmesh::capture::Mode::Import;
    std::string name;
    std::string device; // what took the photos, empty: unknown
    std::string created; // local time, empty: unknown

    _nodiscard std::filesystem::path images(void) const {return this->folder / "images";};
    _nodiscard std::filesystem::path masks(void) const  {return this->folder / "masks";};
    // Photo of the scene without the object (turntable), empty: none
    _nodiscard std::filesystem::path background(void) const;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard std::string_view mode_name(const xmesh::capture::Mode mode);
_nodiscard xmesh::capture::Mode mode_named(std::string_view name); // throws InvalidArgument

_nodiscard bool is_photo(const std::filesystem::path& file);
// File names of the photos of the capture, sorted
_nodiscard std::vector<std::string> list_images(const xmesh::capture::Capture& capture);

// <folder>/manifest.toml. Throws Read: no capture there. Throws Codec: unknown format
_nodiscard xmesh::capture::Capture load_capture(const std::filesystem::path& folder);
void save_capture(const xmesh::capture::Capture& capture); // creates the folders

// <image name, position of the camera in metres> of poses.json (ARCore), empty: none
_nodiscard std::map<std::string, xmesh::geometry::Vec3> read_poses(const xmesh::capture::Capture& capture);
void write_poses(const xmesh::capture::Capture& capture, const std::map<std::string, xmesh::geometry::Vec3>& poses);

// Throws InvalidArgument: the archive exists and `replace` is false. Throws Empty: no photo
void pack_capture(const xmesh::capture::Capture& capture, const std::filesystem::path& archive, const bool replace = false);
// Into a folder that does not exist or is empty. Removed again when the archive is refused
_nodiscard xmesh::capture::Capture unpack_capture(const std::filesystem::path& archive, const std::filesystem::path& folder);

} // namespace end

#endif /* XMESH_CAPTURE_H */
