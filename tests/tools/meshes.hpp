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
    #include <functional>               // std::function
    #include <cstdint>                  // std::uint32_t
    #include <cmath>                    // std::exp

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

// Square of cells x cells squares in the x z plane, facing up, `height` giving y from (x, z)
inline xmesh::mesh::Mesh grid(const int cells, const double side = 1.0, const std::function<double(double, double)>& height = {})
{
    xmesh::mesh::Mesh mesh;
    const double step = side / cells;

    for (int j = 0; j <= cells; ++j) {
        for (int i = 0; i <= cells; ++i) {
            const double x = -side / 2 + i * step;
            const double z = -side / 2 + j * step;

            mesh.positions.push_back({x, height ? height(x, z) : 0.0, z});
        }
    }
    for (int j = 0; j < cells; ++j) {
        for (int i = 0; i < cells; ++i) {
            const std::uint32_t a = static_cast<std::uint32_t>(i + j * (cells + 1));
            const std::uint32_t b = a + static_cast<std::uint32_t>(cells + 1);

            mesh.triangles.push_back({a, b, a + 1});
            mesh.triangles.push_back({a + 1, b, b + 1});
        }
    }
    return mesh;
}

// A relief without any symmetry: only one motion lays it on itself
inline double relief(const double x, const double z)
{
    return 0.3 * x * x + 0.15 * z + 0.2 * std::exp(-30.0 * ((x - 0.2) * (x - 0.2) + (z - 0.1) * (z - 0.1)));
}

} // namespace end

#endif /* TESTS_MESHES_H */
