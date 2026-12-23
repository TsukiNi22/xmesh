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
##  @file meshes.hpp

File Description:
##  Meshes of the tests
\**************************************************************/

#ifndef TESTS_MESHES_H
    #define TESTS_MESHES_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    /* type */
    #include "xmesh/core/mesh/Mesh.hpp" // xmesh::mesh::Mesh

namespace tests::tools { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

// Closed cube around the origin, faces outward
inline xmesh::mesh::Mesh cube(const double side = 1.0)
{
    xmesh::mesh::Mesh mesh;
    const double h = side / 2;

    for (int i = 0; i < 8; ++i)
        mesh.positions.push_back({(i & 1) ? h : -h, (i & 2) ? h : -h, (i & 4) ? h : -h});
    mesh.triangles = {
        {0, 2, 3}, {0, 3, 1}, {4, 5, 7}, {4, 7, 6}, {0, 1, 5}, {0, 5, 4},
        {2, 6, 7}, {2, 7, 3}, {0, 4, 6}, {0, 6, 2}, {1, 3, 7}, {1, 7, 5},
    };
    return mesh;
}

} // namespace end

#endif /* TESTS_MESHES_H */
