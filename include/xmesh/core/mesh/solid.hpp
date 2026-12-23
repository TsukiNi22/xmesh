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
##  @file solid.hpp

File Description:
##  Closed solid from a scan with openings, to print it
\**************************************************************/

#ifndef XMESH_SOLID_H
    #define XMESH_SOLID_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "Mesh.hpp"         // xmesh::mesh::Mesh
    #include <cstddef>          // std::size_t

namespace xmesh::mesh { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Solid {
    std::size_t resolution = 200; // cells along the longest side, 16 to 400
    double gap = 0.015; // openings up to this share of the longest side are closed
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// New surface around what cannot be reached from outside, on a grid: watertight, the colours of the points kept,
// the texture lost. Empty when the source is empty
_nodiscard xmesh::mesh::Mesh make_solid(const xmesh::mesh::Mesh& source, const xmesh::mesh::Solid& options = {});

} // namespace end

#endif /* XMESH_SOLID_H */
