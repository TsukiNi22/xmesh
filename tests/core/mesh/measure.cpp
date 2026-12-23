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
##  @file measure.cpp

File Description:
##  Unit tests of the measures of points and of models
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/mesh/measure.hpp"
#include "../../tools/errors.hpp"
#include "../../tools/meshes.hpp"
#include <gtest/gtest.h>
#include <limits>
#include <vector>

using tests::tools::code_of;

/* ------------------------------- Measure ------------------------------- */

TEST(Measure, TwoPointsGiveALength) {
    const std::vector<xmesh::geometry::Vec3> points = {{0, 0, 0}, {3, 4, 0}};
    const xmesh::mesh::Measure measure = xmesh::mesh::measure(points);

    EXPECT_DOUBLE_EQ(measure.length, 5.0);
    EXPECT_FALSE(measure.area);
    EXPECT_FALSE(measure.perimeter);
    EXPECT_FALSE(measure.volume);
}

TEST(Measure, OutlineAndHeight) {
    const std::vector<xmesh::geometry::Vec3> points = {{0, 0, 0}, {2, 0, 0}, {2, 0, 3}, {0, 0, 3}};
    const xmesh::mesh::Measure measure = xmesh::mesh::measure(points, xmesh::geometry::Vec3{7, 2, 1});

    EXPECT_DOUBLE_EQ(measure.length, 7.0);
    EXPECT_DOUBLE_EQ(measure.perimeter.value(), 10.0);
    EXPECT_NEAR(measure.area.value(), 6.0, 1e-9);
    EXPECT_NEAR(measure.height.value(), 2.0, 1e-9);
    EXPECT_NEAR(measure.volume.value(), 12.0, 1e-9);
}

TEST(Measure, TooFewOrBrokenPoints) {
    const std::vector<xmesh::geometry::Vec3> one = {{0, 0, 0}};
    const std::vector<xmesh::geometry::Vec3> two = {{0, 0, 0}, {1, 0, 0}};
    const std::vector<xmesh::geometry::Vec3> broken = {{0, 0, 0}, {std::numeric_limits<double>::quiet_NaN(), 0, 0}};

    EXPECT_EQ(code_of([&]() {(void)xmesh::mesh::measure(one);}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(code_of([&]() {(void)xmesh::mesh::measure(two, xmesh::geometry::Vec3{0, 1, 0});}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(code_of([&]() {(void)xmesh::mesh::measure(broken);}), utils::exception::InternalCode::InvalidArgument);
}

/* ------------------------------- Figures ------------------------------- */

TEST(Figures, ClosedModelHasAVolume) {
    const xmesh::mesh::Figures figures = xmesh::mesh::figures(tests::tools::cube(2.0));

    EXPECT_NEAR(figures.surface, 24.0, 1e-9);
    EXPECT_NEAR(figures.volume.value(), 8.0, 1e-9);
}

TEST(Figures, OpenModelHasNone) {
    const xmesh::mesh::Figures figures = xmesh::mesh::figures(tests::tools::grid(4, 2.0));

    EXPECT_NEAR(figures.surface, 4.0, 1e-9);
    EXPECT_FALSE(figures.volume);
    EXPECT_EQ(xmesh::mesh::figure_lines(figures, true).size(), 1U);
}

/* ------------------------------- Texts ------------------------------- */

TEST(Texts, UnitFollowsTheSize) {
    EXPECT_EQ(xmesh::mesh::length_text(0.254, true), "25.4 cm");
    EXPECT_EQ(xmesh::mesh::length_text(2.5, true), "2.500 m");
    EXPECT_EQ(xmesh::mesh::area_text(12.0, true), "12.00 m²");
    EXPECT_EQ(xmesh::mesh::volume_text(0.0025, true), "2.50 L");
    EXPECT_EQ(xmesh::mesh::length_text(2.5, false), "2.500 units");
}
