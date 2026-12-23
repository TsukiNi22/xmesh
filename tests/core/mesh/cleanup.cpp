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
##  @file cleanup.cpp

File Description:
##  Unit tests of the cleanup steps: crop, floor, pieces, holes & noise
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/mesh/topology.hpp"
#include "xmesh/core/mesh/cleanup.hpp"
#include "tools/meshes.hpp"
#include <gtest/gtest.h>
#include <cmath>

static xmesh::mesh::Mesh open_cube(const std::size_t missing)
{
    xmesh::mesh::Mesh mesh = tests::tools::cube();

    mesh.triangles.erase(mesh.triangles.begin(), mesh.triangles.begin() + static_cast<std::ptrdiff_t>(missing));
    return mesh;
}

/* ------------------------------- Crop ------------------------------- */
TEST(Cleanup, CropKeepsWhatIsInside) {
    xmesh::mesh::Mesh mesh = tests::tools::grid(4, 4.0);

    xmesh::mesh::crop(mesh, {{-3, -1, -3}, {0.01, 1, 3}});
    EXPECT_EQ(mesh.triangles.size(), 16u);
    EXPECT_DOUBLE_EQ(xmesh::mesh::bounds(mesh).high.x, 0.0);
}

TEST(Cleanup, CropOfACloudKeepsTheColours) {
    xmesh::mesh::Mesh mesh;

    mesh.positions = {{0, 0, 0}, {5, 0, 0}};
    mesh.colors = {{1, 2, 3}, {4, 5, 6}};
    xmesh::mesh::crop(mesh, {{4, -1, -1}, {6, 1, 1}});
    ASSERT_EQ(mesh.positions.size(), 1u);
    EXPECT_EQ(mesh.colors.front(), (xmesh::mesh::Color{4, 5, 6}));
}

/* ------------------------------- Floor ------------------------------ */
TEST(Cleanup, TheGroundUnderAnObjectLeaves) {
    xmesh::mesh::Mesh mesh = tests::tools::grid(20, 10.0);
    xmesh::mesh::Mesh object = tests::tools::cube();

    xmesh::mesh::transform(object, {1.0, {}, {0, 1.0, 0}});
    xmesh::mesh::append(mesh, object);
    EXPECT_TRUE(xmesh::mesh::remove_floor(mesh));
    EXPECT_EQ(mesh.triangles.size(), 12u);
    EXPECT_EQ(mesh.positions.size(), 8u);
}

TEST(Cleanup, AWallIsNotAFloor) {
    xmesh::mesh::Mesh mesh = tests::tools::grid(10, 2.0);

    // Stood up: x becomes the height
    xmesh::mesh::transform(mesh, {1.0, xmesh::geometry::rotation_between({1, 0, 0}, {0, 1, 0}), {}});
    EXPECT_FALSE(xmesh::mesh::remove_floor(mesh));
    EXPECT_EQ(mesh.triangles.size(), 200u);
}

/* ------------------------------ Pieces ------------------------------ */
TEST(Cleanup, SmallLoosePiecesLeave) {
    xmesh::mesh::Mesh mesh = tests::tools::grid(20);
    xmesh::mesh::Mesh crumb = tests::tools::cube(0.1);

    xmesh::mesh::transform(crumb, {1.0, {}, {3, 0, 0}});
    xmesh::mesh::append(mesh, crumb);
    EXPECT_EQ(xmesh::mesh::remove_pieces(mesh), 1u);
    EXPECT_EQ(mesh.triangles.size(), 800u);
    EXPECT_EQ(xmesh::mesh::remove_pieces(mesh), 0u);
}

/* ------------------------------- Holes ------------------------------ */
TEST(Cleanup, AHoleIsClosedAroundItsCentre) {
    xmesh::mesh::Mesh mesh = open_cube(2);

    EXPECT_EQ(xmesh::mesh::fill_holes(mesh), 1u);
    EXPECT_EQ(mesh.positions.size(), 9u);
    EXPECT_EQ(mesh.triangles.size(), 14u);
    EXPECT_TRUE(xmesh::mesh::inspect(mesh).watertight());
}

TEST(Cleanup, AHoleOfOneTriangleNeedsNoPoint) {
    xmesh::mesh::Mesh mesh = open_cube(1);

    EXPECT_EQ(xmesh::mesh::fill_holes(mesh), 1u);
    EXPECT_EQ(mesh.positions.size(), 8u);
    EXPECT_TRUE(xmesh::mesh::inspect(mesh).watertight());
}

TEST(Cleanup, BordersOverTheLimitStayOpen) {
    xmesh::mesh::Mesh mesh = open_cube(2);

    EXPECT_EQ(xmesh::mesh::fill_holes(mesh, 3), 0u);
    EXPECT_EQ(mesh.triangles.size(), 10u);
}

/* ------------------------------ Smooth ------------------------------ */
TEST(Cleanup, SmoothTakesTheNoiseOutAndHoldsTheBorder) {
    xmesh::mesh::Mesh mesh = tests::tools::grid(10);
    const std::size_t centre = 5 + 5 * 11;

    for (std::size_t i = 0; i < mesh.positions.size(); ++i)
        mesh.positions[i].y = (i % 11 + i / 11) % 2 == 0 ? 0.01 : -0.01;

    const xmesh::geometry::Vec3 corner = mesh.positions.front();

    xmesh::mesh::smooth(mesh);
    EXPECT_LT(std::abs(mesh.positions[centre].y), 0.005);
    EXPECT_EQ(mesh.positions.front(), corner);
}
