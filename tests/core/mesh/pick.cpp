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
##  @file pick.cpp

File Description:
##  Unit tests of the picking of a point of a mesh
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/mesh/pick.hpp"
#include "tools/meshes.hpp"
#include <gtest/gtest.h>

/* ------------------------------- pick ------------------------------- */
TEST(Pick, NearestFaceAlongTheRay) {
    const std::optional<xmesh::geometry::Vec3> hit = xmesh::mesh::pick(tests::tools::cube(), {0.1, 0.2, 5}, {0, 0, -1});

    ASSERT_TRUE(hit.has_value());
    EXPECT_NEAR(hit->x, 0.1, 1e-9);
    EXPECT_NEAR(hit->y, 0.2, 1e-9);
    EXPECT_NEAR(hit->z, 0.5, 1e-9);
}

TEST(Pick, NothingOnTheWay) {
    EXPECT_FALSE(xmesh::mesh::pick(tests::tools::cube(), {2, 2, 5}, {0, 0, -1}).has_value());
    EXPECT_FALSE(xmesh::mesh::pick(tests::tools::cube(), {0, 0, 5}, {0, 0, 1}).has_value());
    EXPECT_FALSE(xmesh::mesh::pick({}, {0, 0, 5}, {0, 0, -1}).has_value());
}
