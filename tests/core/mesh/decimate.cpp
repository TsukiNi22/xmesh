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
##  @file decimate.cpp

File Description:
##  Unit tests of the decimation
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/mesh/decimate.hpp"
#include "tools/meshes.hpp"
#include <gtest/gtest.h>

/* ----------------------------- Decimate ----------------------------- */
TEST(Decimate, AFlatSheetKeepsItsShape) {
    xmesh::mesh::Mesh mesh = tests::tools::grid(20, 2.0);

    xmesh::mesh::decimate(mesh, 100);
    EXPECT_LT(mesh.triangles.size(), 200u);
    EXPECT_EQ(xmesh::mesh::bounds(mesh).low, (xmesh::geometry::Vec3{-1, 0, -1}));
    EXPECT_EQ(xmesh::mesh::bounds(mesh).high, (xmesh::geometry::Vec3{1, 0, 1}));
    for (const xmesh::mesh::Triangle& t: mesh.triangles) {
        const xmesh::geometry::Vec3 normal = cross(mesh.positions[t[1]] - mesh.positions[t[0]], mesh.positions[t[2]] - mesh.positions[t[0]]);

        EXPECT_GT(normal.y, 0.0); // no fold, nothing turned over
    }
}

TEST(Decimate, TheTextureFollowsThePoints) {
    xmesh::mesh::Mesh mesh = tests::tools::grid(20);

    mesh.textures = {{"t.png", "data"}};
    for (const xmesh::mesh::Triangle& t: mesh.triangles) {
        for (const std::uint32_t i: t)
            mesh.uvs.push_back({static_cast<float>(mesh.positions[i].x + 0.5), static_cast<float>(mesh.positions[i].z + 0.5)});
    }
    xmesh::mesh::decimate(mesh, 200);
    ASSERT_TRUE(mesh.textured());
    for (std::size_t n = 0; n < mesh.triangles.size(); ++n) {
        for (std::size_t c = 0; c < 3; ++c) {
            const xmesh::geometry::Vec3& p = mesh.positions[mesh.triangles[n][c]];

            EXPECT_FLOAT_EQ(mesh.uvs[n * 3 + c][0], static_cast<float>(p.x + 0.5));
            EXPECT_FLOAT_EQ(mesh.uvs[n * 3 + c][1], static_cast<float>(p.z + 0.5));
        }
    }
}

TEST(Decimate, NothingToDoUnderTheCount) {
    xmesh::mesh::Mesh mesh = tests::tools::cube();

    xmesh::mesh::decimate(mesh, 100);
    EXPECT_EQ(mesh.triangles.size(), 12u);
}
