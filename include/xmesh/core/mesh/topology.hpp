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
##  @file topology.hpp

File Description:
##  How the triangles of a mesh hold together: shared points, pieces, open borders
\**************************************************************/

#ifndef XMESH_TOPOLOGY_H
    #define XMESH_TOPOLOGY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "Mesh.hpp"         // xmesh::mesh::Mesh
    #include <cstddef>          // std::size_t
    #include <cstdint>          // std::uint32_t
    #include <vector>           // std::vector

namespace xmesh::mesh { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Health {
    std::size_t boundary = 0; // edges of one triangle only
    std::size_t nonManifold = 0; // edges of 3 triangles or more, or two sides facing the same way
    std::size_t pieces = 0;
    std::size_t triangles = 0;

    // Closed: it has an inside, a slicer can print it
    _nodiscard inline bool watertight(void) const {return this->triangles > 0 && this->boundary == 0 && this->nonManifold == 0;};
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Points closer than `tolerance` become one (0: the same coordinates), flat triangles leave
void weld(xmesh::mesh::Mesh& mesh, const double tolerance = 0.0);
// Piece of each triangle (0, 1...): triangles sharing a point are of the same piece
_nodiscard std::vector<std::uint32_t> pieces(const xmesh::mesh::Mesh& mesh);
// Open borders as loops of positions, turning the way of their triangles
_nodiscard std::vector<std::vector<std::uint32_t>> boundary_loops(const xmesh::mesh::Mesh& mesh);
_nodiscard xmesh::mesh::Health inspect(const xmesh::mesh::Mesh& mesh);

} // namespace end

#endif /* XMESH_TOPOLOGY_H */
