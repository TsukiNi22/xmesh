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
##  @file masks.hpp

File Description:
##  Masks of a capture: what of each photo belongs to the object
\**************************************************************/

#ifndef XMESH_MASKS_H
    #define XMESH_MASKS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include "Capture.hpp"     // xmesh::capture::Capture
    #include <stop_token>      // std::stop_token
    #include <filesystem>      // std::filesystem::path
    #include <functional>      // std::function
    #include <cstddef>         // std::size_t

namespace xmesh::capture { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using MaskProgress = std::function<void(std::size_t done, std::size_t total)>;

//----------------------------------------------------------------//
/* PROTOTYPE */

// The photo of the scene without the object becomes capture/background.<ext>, replacing the former one.
// Throws InvalidArgument: not a photo. Throws Read: no file there
void set_background(const xmesh::capture::Capture& capture, const std::filesystem::path& photo);
// masks/<photo>.png for every photo which has none (all of them with `replace`), returns how many were written.
// Throws like vision::write_mask
std::size_t make_masks(const xmesh::capture::Capture& capture, const bool replace = false, const xmesh::capture::MaskProgress& progress = {},
    const std::stop_token& stop = {});
_nodiscard bool all_masked(const xmesh::capture::Capture& capture); // false: a photo has no mask, or no photo
// The masked photos, the rest painted black, under the same names in `folder`
void paint_images(const xmesh::capture::Capture& capture, const std::filesystem::path& folder, const std::stop_token& stop = {});

} // namespace end

#endif /* XMESH_MASKS_H */
