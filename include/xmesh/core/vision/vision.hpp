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
##  @file vision.hpp

File Description:
##  Image work done with OpenCV when xmesh is built with it: blur, markers, masks
\**************************************************************/

#ifndef XMESH_VISION_H
    #define XMESH_VISION_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <filesystem>      // std::filesystem::path
    #include <optional>        // std::optional
    #include <string>          // std::string
    #include <vector>          // std::vector
    #include <array>           // std::array

namespace xmesh::vision { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// An ArUco marker seen on a photo, dictionary 4x4_50
struct Marker {
    int id = 0;
    std::array<std::array<double, 2>, 4> corners = {}; // <x, y> in pixels, from the top left corner, clockwise
};

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard bool available(void); // false: built without OpenCV, the calls below find nothing or throw

// Variance of the Laplacian on a 1000 px wide copy, higher is sharper. nullopt: unknown
_nodiscard std::optional<double> sharpness(const std::filesystem::path& image);
_nodiscard std::vector<xmesh::vision::Marker> find_markers(const std::filesystem::path& image);
// Printable SVG, `size` is the side of the black square in millimetres. Throws InvalidAction without OpenCV
_nodiscard std::string marker_svg(const int id, const double size);
// White = the object, black = the rest, as PNG. `background` is a photo without the object, empty: guessed from the frame.
// Throws Read / Write, InvalidAction without OpenCV
void write_mask(const std::filesystem::path& image, const std::filesystem::path& background, const std::filesystem::path& mask);
// Copy of the photo with what its mask leaves out painted black. Throws like write_mask
void paint_masked(const std::filesystem::path& image, const std::filesystem::path& mask, const std::filesystem::path& output);

} // namespace end

#endif /* XMESH_VISION_H */
