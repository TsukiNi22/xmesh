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
##  @file merge.cpp

File Description:
##  Unit tests of the alignment of two passes & of what the second one adds
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/mesh/merge.hpp"
#include "tools/meshes.hpp"
#include <gtest/gtest.h>
#include <optional>

/* -------------------------------- Icp ------------------------------- */
TEST(Merge, AMovedCopyIsBroughtBack) {
    const xmesh::mesh::Mesh fixed = tests::tools::grid(30, 1.0, tests::tools::relief);
    const xmesh::geometry::Mat3 turn = xmesh::geometry::rotation_between({1, 0, 0}, {0, 0, -1});
    xmesh::mesh::Mesh moving = fixed;

    xmesh::mesh::transform(moving, {1.0, turn, {0.5, 0.2, -0.3}});

    const std::optional<xmesh::mesh::Alignment> found = xmesh::mesh::icp(moving, fixed, std::nullopt, false);

    ASSERT_TRUE(found.has_value());
    EXPECT_GT(found->overlap, 0.9);
    for (std::size_t i = 0; i < moving.positions.size(); ++i)
        EXPECT_NEAR((found->similarity.apply(moving.positions[i]) - fixed.positions[i]).length(), 0.0, 0.01);
}

TEST(Merge, TooFewPointsDoNotFit) {
    xmesh::mesh::Mesh mesh;

    mesh.positions = {{0, 0, 0}, {1, 0, 0}};
    EXPECT_FALSE(xmesh::mesh::icp(mesh, tests::tools::cube()).has_value());
}

/* ----------------------------- MergePass ---------------------------- */
TEST(Merge, OnlyWhatIsNewIsAdded) {
    xmesh::mesh::Mesh target = tests::tools::grid(4);
    xmesh::mesh::Mesh other = tests::tools::grid(4);
    xmesh::mesh::Mesh above = tests::tools::grid(4);

    xmesh::mesh::transform(above, {1.0, {}, {0, 1.0, 0}});
    xmesh::mesh::append(other, above);
    EXPECT_EQ(xmesh::mesh::merge_pass(target, other, 0.01), 32u);
    EXPECT_EQ(target.triangles.size(), 64u);
}

TEST(Merge, AnEmptyTargetTakesEverything) {
    xmesh::mesh::Mesh target;

    EXPECT_EQ(xmesh::mesh::merge_pass(target, tests::tools::cube(), 0.01), 12u);
    EXPECT_EQ(target.triangles.size(), 12u);
}
