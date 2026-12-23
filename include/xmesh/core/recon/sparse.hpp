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
##  @file sparse.hpp

File Description:
##  Cameras and poses of a COLMAP text model: projection and triangulation
\**************************************************************/

#ifndef XMESH_SPARSE_H
    #define XMESH_SPARSE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>        // _nodiscard
    #include "../geometry/Vector.hpp" // xmesh::geometry::Vec3, xmesh::geometry::Mat3
    #include <filesystem>             // std::filesystem::path
    #include <optional>               // std::optional
    #include <string>                 // std::string
    #include <vector>                 // std::vector
    #include <array>                  // std::array
    #include <span>                   // std::span

namespace xmesh::recon { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// A registered photo, without distortion (the model of the undistorted folder)
struct View {
    std::string name; // of the image
    xmesh::geometry::Mat3 rotation; // world to camera
    xmesh::geometry::Vec3 translation;
    double fx = 0;
    double fy = 0;
    double cx = 0;
    double cy = 0;

    _nodiscard inline xmesh::geometry::Vec3 centre(void) const {return (transposed(this->rotation) * this->translation) * -1.0;}; // in the world
    _nodiscard xmesh::geometry::Vec3 ray(const double x, const double y) const; // direction of a pixel, unit, in the world
};

struct Sight {
    const xmesh::recon::View* view = nullptr;
    std::array<double, 2> pixel = {};
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// cameras.txt and images.txt. Throws Read / Codec, or Codec on a camera with distortion
_nodiscard std::vector<xmesh::recon::View> read_views(const std::filesystem::path& folder);
// The point closest to the rays of the sights, nullopt: less than 2 or parallel rays
_nodiscard std::optional<xmesh::geometry::Vec3> triangulate(std::span<const xmesh::recon::Sight> sights);

} // namespace end

#endif /* XMESH_SPARSE_H */
