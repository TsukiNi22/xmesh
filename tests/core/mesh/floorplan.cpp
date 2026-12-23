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
##  @file floorplan.cpp

File Description:
##  Unit tests of the floor height and of the floor plan
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/mesh/floorplan.hpp"
#include "tools/errors.hpp"
#include "tools/meshes.hpp"
#include "tools/room.hpp"
#include <gtest/gtest.h>

/* ----------------------------- FloorPlan ---------------------------- */
TEST(FloorPlan, TheFloorIsTheLowestLargeSurfaceFacingUp) {
    xmesh::mesh::Mesh mesh = tests::tools::room();
    xmesh::mesh::Mesh table = tests::tools::grid(2, 1.0);

    xmesh::mesh::transform(table, {1.0, {}, {0, 0.8, 0}});
    xmesh::mesh::append(mesh, table);
    EXPECT_NEAR(xmesh::mesh::floor_height(mesh), 0.0, 0.02);
}

TEST(FloorPlan, TheWallsOfARoomAtTheHeightOfTheCut) {
    const xmesh::mesh::FloorPlan plan = xmesh::mesh::floor_plan(tests::tools::room());

    EXPECT_TRUE(plan.scaled);
    EXPECT_NEAR(plan.floor, 0.0, 0.02);
    EXPECT_DOUBLE_EQ(plan.cut, 1.2);
    ASSERT_EQ(plan.walls.size(), 1u);
    EXPECT_DOUBLE_EQ(plan.walls.front().front().x, plan.walls.front().back().x);
    EXPECT_DOUBLE_EQ(plan.walls.front().front().y, plan.walls.front().back().y);
    EXPECT_NEAR(plan.low.x, -2.0, 0.001);
    EXPECT_NEAR(plan.low.y, -2.0, 0.001);
    EXPECT_NEAR(plan.high.x, 2.0, 0.001);
    EXPECT_NEAR(plan.high.y, 2.0, 0.001);
}

TEST(FloorPlan, WithoutScaleTheCutIsAtHalfTheHeight) {
    xmesh::mesh::Mesh mesh = tests::tools::room();

    mesh.scaled = false;

    const xmesh::mesh::FloorPlan plan = xmesh::mesh::floor_plan(mesh);

    EXPECT_FALSE(plan.scaled);
    EXPECT_NEAR(plan.cut, 2.0, 0.02);
}

TEST(FloorPlan, Refusals) {
    const xmesh::mesh::Mesh mesh = tests::tools::room();
    xmesh::mesh::Mesh cloud = mesh;

    cloud.triangles.clear();
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::mesh::floor_plan(cloud);}), utils::exception::InternalCode::InvalidAction);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::mesh::floor_plan(mesh, 0.0);}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::mesh::floor_plan(mesh, 10.0);}), utils::exception::InternalCode::InvalidAction);
}
