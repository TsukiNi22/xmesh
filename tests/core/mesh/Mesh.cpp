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
##  @file Mesh.cpp

File Description:
##  Unit tests of the mesh operations
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/mesh/Mesh.hpp"
#include "tools/errors.hpp"
#include "tools/meshes.hpp"
#include <gtest/gtest.h>
#include <limits>
#include <vector>

/* ------------------------------- Mesh ------------------------------- */
TEST(Mesh, BoundsOfACube) {
    const xmesh::mesh::Bounds bounds = xmesh::mesh::bounds(tests::tools::cube(2.0));

    EXPECT_DOUBLE_EQ(bounds.size().x, 2.0);
    EXPECT_DOUBLE_EQ(bounds.centre().length(), 0.0);
    EXPECT_DOUBLE_EQ(xmesh::mesh::bounds({}).size().length(), 0.0);
}

TEST(Mesh, CheckRefusesBrokenData) {
    xmesh::mesh::Mesh mesh = tests::tools::cube();

    EXPECT_NO_THROW(xmesh::mesh::check_mesh(mesh));
    mesh.triangles.push_back({0, 1, 8});
    EXPECT_EQ(tests::tools::code_of([&mesh] {xmesh::mesh::check_mesh(mesh);}), utils::exception::InternalCode::Codec);

    mesh = tests::tools::cube();
    mesh.colors = {{1, 2, 3}};
    EXPECT_EQ(tests::tools::code_of([&mesh] {xmesh::mesh::check_mesh(mesh);}), utils::exception::InternalCode::Codec);

    mesh = tests::tools::cube();
    mesh.positions[0].x = std::numeric_limits<double>::quiet_NaN();
    EXPECT_EQ(tests::tools::code_of([&mesh] {xmesh::mesh::check_mesh(mesh);}), utils::exception::InternalCode::Codec);
}

TEST(Mesh, TransformMovesThePoints) {
    xmesh::mesh::Mesh mesh = tests::tools::cube();

    xmesh::mesh::transform(mesh, {3.0, {}, {1, 0, 0}});
    EXPECT_DOUBLE_EQ(xmesh::mesh::bounds(mesh).size().y, 3.0);
    EXPECT_DOUBLE_EQ(xmesh::mesh::bounds(mesh).centre().x, 1.0);
}

TEST(Mesh, NormalsPointOutward) {
    const xmesh::mesh::Mesh mesh = tests::tools::cube();
    const std::vector<xmesh::geometry::Vec3> normals = xmesh::mesh::vertex_normals(mesh);

    ASSERT_EQ(normals.size(), mesh.positions.size());
    for (std::size_t i = 0; i < normals.size(); ++i)
        EXPECT_GT(dot(normals[i], mesh.positions[i]), 0.0);
}

TEST(Mesh, DropsThePointsOfNoTriangle) {
    xmesh::mesh::Mesh mesh = tests::tools::cube();
    xmesh::mesh::Mesh cloud;

    mesh.positions.push_back({9, 9, 9});
    xmesh::mesh::drop_unused_positions(mesh);
    EXPECT_EQ(mesh.positions.size(), 8u);

    cloud.positions = {{0, 0, 0}, {1, 1, 1}};
    xmesh::mesh::drop_unused_positions(cloud);
    EXPECT_EQ(cloud.positions.size(), 2u);
}

TEST(Mesh, KeepTriangles) {
    xmesh::mesh::Mesh mesh = tests::tools::cube();
    std::vector<bool> keep(mesh.triangles.size(), false);

    keep[0] = true;
    keep[1] = true;
    xmesh::mesh::keep_triangles(mesh, keep);
    EXPECT_EQ(mesh.triangles.size(), 2u);
    EXPECT_EQ(mesh.positions.size(), 4u);
    EXPECT_NO_THROW(xmesh::mesh::check_mesh(mesh));
}

TEST(Mesh, AppendShiftsTheIndexes) {
    xmesh::mesh::Mesh mesh = tests::tools::cube();

    xmesh::mesh::append(mesh, tests::tools::cube(2.0));
    EXPECT_EQ(mesh.positions.size(), 16u);
    EXPECT_EQ(mesh.triangles.size(), 24u);
    EXPECT_GE(mesh.triangles.back()[0], 8u);
    EXPECT_NO_THROW(xmesh::mesh::check_mesh(mesh));
}
