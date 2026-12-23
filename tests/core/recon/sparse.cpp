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
##  @file sparse.cpp

File Description:
##  Unit tests of the cameras of COLMAP & of the triangulation
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/recon/sparse.hpp"
#include "tools/TempDir.hpp"
#include "tools/errors.hpp"
#include <gtest/gtest.h>
#include <vector>

/* ------------------------------- Views ------------------------------ */
TEST(Sparse, ReadsTheCamerasAsText) {
    const tests::tools::TempDir folder;

    tests::tools::put(folder / "cameras.txt", "# id model width height params\n1 PINHOLE 100 100 50 50 50 50\n");
    tests::tools::put(folder / "images.txt", "# two lines per image\n1 1 0 0 0 0 0 0 1 a.jpg\n\n2 1 0 0 0 -1 0 0 1 b.jpg\n\n");

    const std::vector<xmesh::recon::View> views = xmesh::recon::read_views(folder.path());

    ASSERT_EQ(views.size(), 2u);
    EXPECT_EQ(views[1].name, "b.jpg");
    EXPECT_NEAR(views[1].centre().x, 1.0, 1e-9);
    EXPECT_DOUBLE_EQ(views[0].fx, 50.0);

    // Seen at (55, 50) and (45, 50): the point (0.5, 0, 5)
    const std::vector<xmesh::recon::Sight> sights = {{&views[0], {55, 50}}, {&views[1], {45, 50}}};
    const std::optional<xmesh::geometry::Vec3> point = xmesh::recon::triangulate(sights);

    ASSERT_TRUE(point.has_value());
    EXPECT_NEAR(point->x, 0.5, 1e-6);
    EXPECT_NEAR(point->z, 5.0, 1e-6);
}

TEST(Sparse, DistortedCamerasAreRefused) {
    const tests::tools::TempDir folder;

    tests::tools::put(folder / "cameras.txt", "1 SIMPLE_RADIAL 100 100 50 50 50 0.1\n");
    tests::tools::put(folder / "images.txt", "1 1 0 0 0 0 0 0 1 a.jpg\n\n");
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::recon::read_views(folder.path());}), utils::exception::InternalCode::Codec);
}

TEST(Sparse, MissingFiles) {
    const tests::tools::TempDir folder;

    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::recon::read_views(folder.path());}), utils::exception::InternalCode::Read);
}

/* ---------------------------- triangulate --------------------------- */
TEST(Sparse, TriangulationNeedsTwoDifferentViews) {
    const xmesh::recon::View view = {"a.jpg", {}, {}, 50, 50, 50, 50};
    const std::vector<xmesh::recon::Sight> one = {{&view, {50, 50}}};
    const std::vector<xmesh::recon::Sight> twice = {{&view, {50, 50}}, {&view, {50, 50}}};

    EXPECT_FALSE(xmesh::recon::triangulate(one).has_value());
    EXPECT_FALSE(xmesh::recon::triangulate(twice).has_value());
}
