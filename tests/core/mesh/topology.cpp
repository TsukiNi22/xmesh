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
##  @file topology.cpp

File Description:
##  Unit tests of the weld, the pieces, the borders & the health of a mesh
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/mesh/topology.hpp"
#include "tools/meshes.hpp"
#include <gtest/gtest.h>
#include <utility>

/* ------------------------------ Health ------------------------------ */
TEST(Topology, AClosedCubeIsWatertight) {
    const xmesh::mesh::Health health = xmesh::mesh::inspect(tests::tools::cube());

    EXPECT_EQ(health.triangles, 12u);
    EXPECT_EQ(health.pieces, 1u);
    EXPECT_EQ(health.boundary, 0u);
    EXPECT_EQ(health.nonManifold, 0u);
    EXPECT_TRUE(health.watertight());
    EXPECT_FALSE(xmesh::mesh::inspect({}).watertight());
}

TEST(Topology, AnOpenCubeHasOneBorder) {
    xmesh::mesh::Mesh mesh = tests::tools::cube();

    mesh.triangles.erase(mesh.triangles.begin(), mesh.triangles.begin() + 2);
    EXPECT_EQ(xmesh::mesh::inspect(mesh).boundary, 4u);
    ASSERT_EQ(xmesh::mesh::boundary_loops(mesh).size(), 1u);
    EXPECT_EQ(xmesh::mesh::boundary_loops(mesh).front().size(), 4u);
    EXPECT_FALSE(xmesh::mesh::inspect(mesh).watertight());
}

TEST(Topology, ATurnedTriangleIsNotManifold) {
    xmesh::mesh::Mesh mesh = tests::tools::cube();

    std::swap(mesh.triangles[0][1], mesh.triangles[0][2]);
    EXPECT_GT(xmesh::mesh::inspect(mesh).nonManifold, 0u);
}

/* ------------------------------ Pieces ------------------------------ */
TEST(Topology, TwoCubesAreTwoPieces) {
    xmesh::mesh::Mesh mesh = tests::tools::cube();
    xmesh::mesh::Mesh other = tests::tools::cube();

    xmesh::mesh::transform(other, {1.0, {}, {5, 0, 0}});
    xmesh::mesh::append(mesh, other);
    EXPECT_EQ(xmesh::mesh::inspect(mesh).pieces, 2u);
    EXPECT_EQ(xmesh::mesh::pieces(mesh).size(), 24u);
}

/* ------------------------------- Weld ------------------------------- */
TEST(Topology, WeldJoinsThePointsAtTheSamePlace) {
    const xmesh::mesh::Mesh cube = tests::tools::cube();
    xmesh::mesh::Mesh mesh;

    for (const xmesh::mesh::Triangle& t: cube.triangles) {
        const std::uint32_t first = static_cast<std::uint32_t>(mesh.positions.size());

        for (const std::uint32_t i: t)
            mesh.positions.push_back(cube.positions[i]);
        mesh.triangles.push_back({first, first + 1, first + 2});
    }
    xmesh::mesh::weld(mesh);
    EXPECT_EQ(mesh.positions.size(), 8u);
    EXPECT_TRUE(xmesh::mesh::inspect(mesh).watertight());
}

TEST(Topology, WeldDropsTheTrianglesLeftFlat) {
    xmesh::mesh::Mesh mesh;

    mesh.positions = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0.001, 0, 0}};
    mesh.triangles = {{0, 1, 2}, {0, 3, 2}};
    xmesh::mesh::weld(mesh, 0.01);
    EXPECT_EQ(mesh.triangles.size(), 1u);
    EXPECT_EQ(mesh.positions.size(), 3u);
}
