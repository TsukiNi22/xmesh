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
##  @file solid.cpp

File Description:
##  Unit tests of the closed solid made to be printed
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/mesh/topology.hpp"
#include "xmesh/core/mesh/solid.hpp"
#include "tools/meshes.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Solid ------------------------------ */
TEST(Solid, ACubeStaysACube) {
    xmesh::mesh::Mesh source = tests::tools::cube();

    source.colors.assign(source.positions.size(), {10, 20, 30});

    const xmesh::mesh::Mesh solid = xmesh::mesh::make_solid(source, {40});

    EXPECT_TRUE(xmesh::mesh::inspect(solid).watertight());
    EXPECT_EQ(xmesh::mesh::inspect(solid).pieces, 1u);
    EXPECT_NEAR(xmesh::mesh::bounds(solid).size().x, 1.0, 0.15);
    ASSERT_TRUE(solid.colored());
    EXPECT_EQ(solid.colors.front(), (xmesh::mesh::Color{10, 20, 30}));
}

TEST(Solid, AnOpenShellBecomesWatertight) {
    xmesh::mesh::Mesh source = tests::tools::cube();

    source.triangles.erase(source.triangles.begin(), source.triangles.begin() + 2);
    EXPECT_TRUE(xmesh::mesh::inspect(xmesh::mesh::make_solid(source, {40})).watertight());
}

TEST(Solid, NothingGivesNothing) {
    EXPECT_TRUE(xmesh::mesh::make_solid({}).positions.empty());
}
