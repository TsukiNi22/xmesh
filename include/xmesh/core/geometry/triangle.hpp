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
##  @file triangle.hpp

File Description:
##  Closest point of a triangle
\**************************************************************/

#ifndef XMESH_TRIANGLE_H
    #define XMESH_TRIANGLE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _hot, _nodiscard
    #include "Vector.hpp"       // xmesh::geometry::Vec3

namespace xmesh::geometry { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// Point of the triangle <a, b, c> closest to p (regions of Voronoi, Ericson)
_hot _nodiscard xmesh::geometry::Vec3 closest_on_triangle(const xmesh::geometry::Vec3& p, const xmesh::geometry::Vec3& a,
    const xmesh::geometry::Vec3& b, const xmesh::geometry::Vec3& c);

} // namespace end

#endif /* XMESH_TRIANGLE_H */
