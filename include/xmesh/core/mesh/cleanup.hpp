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
##  @file cleanup.hpp

File Description:
##  Cleanup of a model: crop, floor, loose pieces, holes and noise
\**************************************************************/

#ifndef XMESH_CLEANUP_H
    #define XMESH_CLEANUP_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "Mesh.hpp"         // xmesh::mesh::Mesh, Bounds
    #include <cstddef>          // std::size_t

namespace xmesh::mesh { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Keeps what is inside the box (a triangle: all its corners)
void crop(xmesh::mesh::Mesh& mesh, const xmesh::mesh::Bounds& box);
// The mesh is Y up: removes the large flat ground at its bottom and what is under it. false: none found
_nodiscard bool remove_floor(xmesh::mesh::Mesh& mesh);
// Removes the pieces with fewer triangles than `fraction` of the largest one, returns how many
std::size_t remove_pieces(xmesh::mesh::Mesh& mesh, const double fraction = 0.05);
// Closes the open borders with a fan around their centre, returns how many. `limit`: longest border in edges, 0 = any
std::size_t fill_holes(xmesh::mesh::Mesh& mesh, const std::size_t limit = 0);
// Takes the noise out without shrinking (Taubin), open borders stay where they are
void smooth(xmesh::mesh::Mesh& mesh, const std::size_t iterations = 10);

} // namespace end

#endif /* XMESH_CLEANUP_H */
