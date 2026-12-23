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
##  @file decimate.hpp

File Description:
##  Fewer triangles, the same shape (quadric error)
\**************************************************************/

#ifndef XMESH_DECIMATE_H
    #define XMESH_DECIMATE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _hot
    #include "Mesh.hpp"         // xmesh::mesh::Mesh
    #include <cstddef>          // std::size_t

namespace xmesh::mesh { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Down to `triangles` when the shape allows it. A point is moved onto a neighbour, never elsewhere:
// colours and textures stay right, the seams of a texture are not crossed
_hot void decimate(xmesh::mesh::Mesh& mesh, const std::size_t triangles);

} // namespace end

#endif /* XMESH_DECIMATE_H */
