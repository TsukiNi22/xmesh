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
##  @file Vector.cpp

File Description:
##  Unit tests of the vectors, the rotations & the similarities
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/geometry/Vector.hpp"
#include <gtest/gtest.h>
#include <numbers>
#include <array>
#include <cmath>

static void near(const xmesh::geometry::Vec3& a, const xmesh::geometry::Vec3& b)
{
    EXPECT_NEAR(a.x, b.x, 1e-9);
    EXPECT_NEAR(a.y, b.y, 1e-9);
    EXPECT_NEAR(a.z, b.z, 1e-9);
}

/* ------------------------------- Vec3 ------------------------------- */
TEST(Vec3, Products) {
    EXPECT_DOUBLE_EQ(xmesh::geometry::dot({1, 2, 3}, {4, 5, 6}), 32.0);
    near(xmesh::geometry::cross({1, 0, 0}, {0, 1, 0}), {0, 0, 1});
    EXPECT_DOUBLE_EQ((xmesh::geometry::Vec3{3, 4, 0}.length()), 5.0);
    EXPECT_DOUBLE_EQ((xmesh::geometry::Vec3{1, 2, 3}.at(2)), 3.0);
}

TEST(Vec3, NormalizedNullStaysNull) {
    near(xmesh::geometry::normalized({0, 0, 0}), {0, 0, 0});
    near(xmesh::geometry::normalized({0, 0, 5}), {0, 0, 1});
}

/* ------------------------------- Mat3 ------------------------------- */
TEST(Mat3, QuarterTurnAroundZ) {
    const double half = std::sqrt(0.5);
    const xmesh::geometry::Mat3 turn = xmesh::geometry::from_quaternion(half, 0, 0, half);

    near(turn * xmesh::geometry::Vec3{1, 0, 0}, {0, 1, 0});
    near(transposed(turn) * (turn * xmesh::geometry::Vec3{1, 2, 3}), {1, 2, 3});
}

TEST(Mat3, NullQuaternionIsTheIdentity) {
    near(xmesh::geometry::from_quaternion(0, 0, 0, 0) * xmesh::geometry::Vec3{1, 2, 3}, {1, 2, 3});
}

TEST(Mat3, RotationBetween) {
    near(xmesh::geometry::rotation_between({1, 0, 0}, {0, 1, 0}) * xmesh::geometry::Vec3{1, 0, 0}, {0, 1, 0});
    near(xmesh::geometry::rotation_between({0, 1, 0}, {0, -1, 0}) * xmesh::geometry::Vec3{0, 1, 0}, {0, -1, 0});
    near(xmesh::geometry::rotation_between({1, 0, 0}, {-1, 0, 0}) * xmesh::geometry::Vec3{1, 0, 0}, {-1, 0, 0});
}

TEST(Mat3, BackToAQuaternion) {
    // One turn of each branch: small, then half turns around x, y and z
    for (const std::array<double, 4>& q: {std::array<double, 4>{0.8, 0.6, 0.0, 0.0}, {0.0, 1.0, 0.0, 0.0}, {0.0, 0.0, 1.0, 0.0}, {0.0, 0.0, 0.0, 1.0}}) {
        const std::array<double, 4> back = xmesh::geometry::to_quaternion(xmesh::geometry::from_quaternion(q[0], q[1], q[2], q[3]));

        for (std::size_t i = 0; i < 4; ++i)
            EXPECT_NEAR(back[i], q[i], 1e-9);
    }
}

/* ---------------------------- Similarity ---------------------------- */
TEST(Similarity, ComposeAppliesTheFirstOne) {
    const xmesh::geometry::Similarity first = {2.0, {}, {1, 0, 0}};
    const xmesh::geometry::Similarity then = {3.0, xmesh::geometry::rotation_between({1, 0, 0}, {0, 1, 0}), {0, 0, 1}};
    const xmesh::geometry::Vec3 point = {1, 2, 3};

    near(compose(then, first).apply(point), then.apply(first.apply(point)));
}

TEST(Similarity, TheInverseUndoesIt) {
    const xmesh::geometry::Similarity motion = {2.0, xmesh::geometry::rotation_between({1, 0, 0}, {0, 1, 0}), {3, -1, 0.5}};
    const xmesh::geometry::Vec3 p = {1, 2, 3};

    near(inverse(motion).apply(motion.apply(p)), p);
    near(motion.apply(inverse(motion).apply(p)), p);
}
