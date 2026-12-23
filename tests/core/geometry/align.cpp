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
##  @file align.cpp

File Description:
##  Unit tests of the alignment of two sets of points & of the plane fitting
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/geometry/align.hpp"
#include <gtest/gtest.h>
#include <vector>
#include <cmath>

/* ------------------------------- align ------------------------------ */
TEST(Align, FindsScaleRotationAndTranslation) {
    const std::vector<xmesh::geometry::Vec3> from = {{0, 0, 0}, {1, 0, 0}, {0, 2, 0}, {0, 0, 3}, {1, 1, 1}};
    const xmesh::geometry::Similarity known = {2.5, xmesh::geometry::rotation_between({1, 0, 0}, {0, 0, 1}), {4, -1, 2}};
    std::vector<xmesh::geometry::Vec3> to;

    for (const xmesh::geometry::Vec3& p: from)
        to.push_back(known.apply(p));

    const std::optional<xmesh::geometry::Similarity> found = xmesh::geometry::align(from, to);

    ASSERT_TRUE(found.has_value());
    EXPECT_NEAR(found->scale, 2.5, 1e-6);
    for (std::size_t i = 0; i < from.size(); ++i)
        EXPECT_NEAR((found->apply(from[i]) - to[i]).length(), 0.0, 1e-6);
}

TEST(Align, WithoutScaleKeepsIt) {
    const std::vector<xmesh::geometry::Vec3> from = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
    const std::vector<xmesh::geometry::Vec3> to = {{0, 0, 0}, {2, 0, 0}, {0, 2, 0}};
    const std::optional<xmesh::geometry::Similarity> found = xmesh::geometry::align(from, to, false);

    ASSERT_TRUE(found.has_value());
    EXPECT_DOUBLE_EQ(found->scale, 1.0);
}

TEST(Align, RefusesWhatCannotBeAligned) {
    const std::vector<xmesh::geometry::Vec3> two = {{0, 0, 0}, {1, 0, 0}};
    const std::vector<xmesh::geometry::Vec3> three = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
    const std::vector<xmesh::geometry::Vec3> same = {{1, 1, 1}, {1, 1, 1}, {1, 1, 1}};

    EXPECT_FALSE(xmesh::geometry::align(two, two).has_value());
    EXPECT_FALSE(xmesh::geometry::align(three, two).has_value());
    EXPECT_FALSE(xmesh::geometry::align(same, three).has_value());
}

/* ----------------------------- fit_plane ---------------------------- */
TEST(FitPlane, FloorWithOutliers) {
    std::vector<xmesh::geometry::Vec3> points;

    for (int x = 0; x < 10; ++x)
        for (int z = 0; z < 10; ++z)
            points.push_back({x * 0.1, 0.0, z * 0.1});
    points.push_back({0.5, 1.0, 0.5});
    points.push_back({0.2, 2.0, 0.1});

    const std::optional<xmesh::geometry::Plane> plane = xmesh::geometry::fit_plane(points, 0.01);

    ASSERT_TRUE(plane.has_value());
    EXPECT_NEAR(std::abs(plane->normal.y), 1.0, 1e-6);
    EXPECT_NEAR(plane->distance({0.3, 0.0, 0.7}), 0.0, 1e-6);
}

TEST(FitPlane, NeedsThreePoints) {
    const std::vector<xmesh::geometry::Vec3> two = {{0, 0, 0}, {1, 0, 0}};

    EXPECT_FALSE(xmesh::geometry::fit_plane(two, 0.01).has_value());
}
