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
##  @file room.hpp

File Description:
##  A room without ceiling, shared by the floor plan tests
\**************************************************************/

#ifndef TESTS_ROOM_H
    #define TESTS_ROOM_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    /* type */
    #include "xmesh/core/mesh/Mesh.hpp" // xmesh::mesh::Mesh
    #include "meshes.hpp"               // tests::tools::cube, tests::tools::grid

namespace tests::tools { // namespace start
//----------------------------------------------------------------//
/* PROTOTYPE */

// 4 x 4 m and 4 m high, the floor at 0, in metres
inline xmesh::mesh::Mesh room(void)
{
    xmesh::mesh::Mesh walls = cube(4.0);

    // Without its bottom and its top
    walls.triangles.erase(walls.triangles.begin() + 4, walls.triangles.begin() + 8);
    xmesh::mesh::transform(walls, {1.0, {}, {0, 2.0, 0}});
    xmesh::mesh::append(walls, grid(4, 4.0));
    walls.scaled = true;
    return walls;
}

} // namespace end

#endif /* TESTS_ROOM_H */
