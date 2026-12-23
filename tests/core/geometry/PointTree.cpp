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
##  @file PointTree.cpp

File Description:
##  Unit tests of the k-d tree & of the closest point of a triangle
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/geometry/PointTree.hpp"
#include "xmesh/core/geometry/triangle.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <random>
#include <vector>

/* ----------------------------- PointTree ---------------------------- */
TEST(PointTree, AnEmptyTreeFindsNothing) {
    const xmesh::geometry::PointTree tree({});

    EXPECT_EQ(tree.size(), 0u);
    EXPECT_FALSE(tree.nearest({0, 0, 0}).has_value());
}

TEST(PointTree, NothingFartherThanTheRadius) {
    const xmesh::geometry::PointTree tree({{1, 0, 0}});

    EXPECT_FALSE(tree.nearest({0, 0, 0}, 0.5).has_value());
    ASSERT_TRUE(tree.nearest({0, 0, 0}, 2.0).has_value());
    EXPECT_DOUBLE_EQ(tree.nearest({0, 0, 0}, 2.0)->distance, 1.0);
}

TEST(PointTree, SameAsTryingEveryPoint) {
    std::mt19937 random(7);
    std::uniform_real_distribution<double> at(-1.0, 1.0);
    std::vector<xmesh::geometry::Vec3> points;

    for (int i = 0; i < 500; ++i)
        points.push_back({at(random), at(random), at(random)});

    const xmesh::geometry::PointTree tree(points);

    for (int n = 0; n < 100; ++n) {
        const xmesh::geometry::Vec3 p = {at(random), at(random), at(random)};
        double best = (p - points[0]).length();

        for (const xmesh::geometry::Vec3& point: points)
            best = std::min(best, (p - point).length());

        const std::optional<xmesh::geometry::Nearest> found = tree.nearest(p);

        ASSERT_TRUE(found.has_value());
        EXPECT_NEAR(found->distance, best, 1e-12);
        EXPECT_NEAR((p - tree.point(found->index)).length(), best, 1e-12);
    }
}

/* ----------------------------- Triangle ----------------------------- */
TEST(Triangle, EveryRegion) {
    const xmesh::geometry::Vec3 a = {0, 0, 0};
    const xmesh::geometry::Vec3 b = {1, 0, 0};
    const xmesh::geometry::Vec3 c = {0, 1, 0};
    const std::vector<std::pair<xmesh::geometry::Vec3, xmesh::geometry::Vec3>> cases = {
        {{0.2, 0.2, 3}, {0.2, 0.2, 0}}, // face
        {{-1, -1, 0}, {0, 0, 0}}, // corner a
        {{2, -1, 0}, {1, 0, 0}}, // corner b
        {{-1, 2, 0}, {0, 1, 0}}, // corner c
        {{0.5, -1, 0}, {0.5, 0, 0}}, // side ab
        {{-1, 0.5, 0}, {0, 0.5, 0}}, // side ac
        {{1, 1, 0}, {0.5, 0.5, 0}}, // side bc
    };

    for (const auto &[p, expected]: cases) {
        const xmesh::geometry::Vec3 found = closest_on_triangle(p, a, b, c);

        EXPECT_NEAR((found - expected).length(), 0.0, 1e-12) << p.x << " " << p.y << " " << p.z;
    }
}

TEST(Triangle, WithoutAreaGivesOneOfItsPoints) {
    const xmesh::geometry::Vec3 a = {1, 1, 1};

    EXPECT_EQ(closest_on_triangle({5, 5, 5}, a, a, a), a);
}
