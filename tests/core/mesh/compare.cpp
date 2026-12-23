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
##  @file compare.cpp

File Description:
##  Unit tests of the distances between two scans and of their colors
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/mesh/compare.hpp"
#include "tools/errors.hpp"
#include "tools/meshes.hpp"
#include <gtest/gtest.h>
#include <vector>

/* -------------------------- SurfaceDistances ------------------------ */
TEST(Compare, TheSameScanIsAtNoDistance) {
    const xmesh::mesh::Mesh mesh = tests::tools::cube();

    for (const double distance: xmesh::mesh::surface_distances(mesh, mesh))
        EXPECT_NEAR(distance, 0.0, 1e-9);
}

TEST(Compare, TheDistanceIsToTheSurfaceNotToThePoints) {
    const xmesh::mesh::Mesh reference = tests::tools::grid(2);
    xmesh::mesh::Mesh above = tests::tools::grid(7, 0.8);

    xmesh::mesh::transform(above, {1.0, {}, {0, 0.1, 0}});
    for (const double distance: xmesh::mesh::surface_distances(above, reference))
        EXPECT_NEAR(distance, 0.1, 0.001);
}

TEST(Compare, ACloudIsComparedPointByPoint) {
    xmesh::mesh::Mesh reference;
    xmesh::mesh::Mesh other;

    reference.positions = {{0, 0, 0}};
    other.positions = {{3, 4, 0}};

    const std::vector<double> distances = xmesh::mesh::surface_distances(other, reference);

    ASSERT_EQ(distances.size(), 1u);
    EXPECT_DOUBLE_EQ(distances.front(), 5.0);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::mesh::surface_distances({}, reference);}),
        utils::exception::InternalCode::InvalidArgument);
}

/* ------------------------------ Deviation --------------------------- */
TEST(Compare, TheFiguresOfTheDistances) {
    const std::vector<double> distances = {0.0, 1.0, 0.0, 0.0};
    const xmesh::mesh::Deviation found = xmesh::mesh::deviation(distances, 0.5);

    EXPECT_DOUBLE_EQ(found.mean, 0.25);
    EXPECT_DOUBLE_EQ(found.median, 0.0);
    EXPECT_DOUBLE_EQ(found.largest, 1.0);
    EXPECT_DOUBLE_EQ(found.within, 0.75);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::mesh::deviation(distances, 0.0);}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(tests::tools::code_of([] {(void)xmesh::mesh::deviation({}, 1.0);}), utils::exception::InternalCode::InvalidArgument);
}

/* ------------------------------- HeatMap ---------------------------- */
TEST(Compare, GreenWithinTheToleranceRedFarFromIt) {
    xmesh::mesh::Mesh mesh;

    mesh.positions = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
    mesh.triangles = {{0, 1, 2}};

    const std::vector<double> distances = {0.5, 2.0, 30.0};
    const xmesh::mesh::Mesh colored = xmesh::mesh::heat_map(mesh, distances, 1.0);

    ASSERT_TRUE(colored.colored());
    EXPECT_EQ(colored.colors[0], (xmesh::mesh::Color{46, 160, 87}));
    EXPECT_EQ(colored.colors[1], (xmesh::mesh::Color{224, 190, 40}));
    EXPECT_EQ(colored.colors[2], (xmesh::mesh::Color{207, 62, 54}));
    EXPECT_EQ(colored.triangles.size(), 1u);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::mesh::heat_map(tests::tools::cube(), distances, 1.0);}),
        utils::exception::InternalCode::InvalidArgument);
}
