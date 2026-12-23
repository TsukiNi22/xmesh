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
##  @file pick.hpp

File Description:
##  Point of a model under a ray, for the measures picked on screen
\**************************************************************/

#ifndef XMESH_PICK_H
    #define XMESH_PICK_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>        // _hot, _nodiscard
    #include "../geometry/Vector.hpp" // xmesh::geometry::Vec3
    #include "Mesh.hpp"               // xmesh::mesh::Mesh
    #include <optional>               // std::optional

namespace xmesh::mesh { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// First triangle hit by the ray; of a point cloud, the point seen closest to it. nullopt: nothing there
_hot _nodiscard std::optional<xmesh::geometry::Vec3> pick(const xmesh::mesh::Mesh& mesh,
    const xmesh::geometry::Vec3& origin, const xmesh::geometry::Vec3& direction);

} // namespace end

#endif /* XMESH_PICK_H */
