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
##  @file merge.hpp

File Description:
##  Merge of two passes of the same subject: alignment, then what the second one adds
\**************************************************************/

#ifndef XMESH_MERGE_H
    #define XMESH_MERGE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../geometry/Vector.hpp"   // xmesh::geometry::Similarity
    #include "Mesh.hpp"                 // xmesh::mesh::Mesh
    #include <optional>                 // std::optional
    #include <cstddef>                  // std::size_t

namespace xmesh::mesh { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Alignment {
    xmesh::geometry::Similarity similarity; // moving -> fixed
    double rms = 0.0; // of the pairs kept, in the unit of the fixed mesh
    double overlap = 0.0; // share of the moving points which have a neighbour in the fixed mesh
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Fits `moving` onto `fixed` (iterative closest point, the worst pairs left out). Without `start` the 24 quarter
// turns are tried, which suits two captures standing up. with_scale false: both meshes are already in meters.
// nullopt: no fit good enough, give a start from points picked by hand
_nodiscard std::optional<xmesh::mesh::Alignment> icp(const xmesh::mesh::Mesh& moving, const xmesh::mesh::Mesh& fixed,
    const std::optional<xmesh::geometry::Similarity>& start = std::nullopt, const bool with_scale = true);

// Adds to `target` the triangles of `other` (already aligned) farther than `tolerance` from it, returns how many
std::size_t merge_pass(xmesh::mesh::Mesh& target, const xmesh::mesh::Mesh& other, const double tolerance);

} // namespace end

#endif /* XMESH_MERGE_H */
