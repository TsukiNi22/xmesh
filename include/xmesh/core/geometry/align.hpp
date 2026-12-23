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
##  @file align.hpp

File Description:
##  Fit of one set of points onto another, and of a plane in a cloud
\**************************************************************/

#ifndef XMESH_ALIGN_H
    #define XMESH_ALIGN_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "Vector.hpp"       // xmesh::geometry::Vec3, Similarity
    #include <optional>         // std::optional
    #include <cstddef>          // std::size_t
    #include <cstdint>          // std::uint32_t
    #include <vector>           // std::vector
    #include <span>             // std::span

namespace xmesh::geometry { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Plane {
    xmesh::geometry::Vec3 normal = {0.0, 1.0, 0.0}; // unit
    double offset = 0.0; // dot(normal, p) = offset on the plane

    _nodiscard inline double distance(const xmesh::geometry::Vec3& p) const {return dot(this->normal, p) - this->offset;}; // signed
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Similarity bringing `from` onto `to`, pair by pair (Horn). nullopt: fewer than 3 pairs, different sizes
// or points all at the same place. with_scale false: rigid motion only
_nodiscard std::optional<xmesh::geometry::Similarity> align(std::span<const xmesh::geometry::Vec3> from, std::span<const xmesh::geometry::Vec3> to,
    const bool with_scale = true);

// Plane holding the most points within `tolerance` (RANSAC, same result for the same points).
// nullopt: fewer than 3 points or no plane found
_nodiscard std::optional<xmesh::geometry::Plane> fit_plane(std::span<const xmesh::geometry::Vec3> points, const double tolerance,
    const std::size_t iterations = 500, const std::uint32_t seed = 1);

} // namespace end

#endif /* XMESH_ALIGN_H */
