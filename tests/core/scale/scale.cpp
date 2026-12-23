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
##  @file scale.cpp

File Description:
##  Unit tests of the real scale: measures, reference objects & camera positions
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/scale/scale.hpp"
#include "tools/errors.hpp"
#include <gtest/gtest.h>
#include <vector>
#include <string>
#include <map>

/* ------------------------------ Sources ----------------------------- */
TEST(Scale, SourceNames) {
    for (const xmesh::scale::Source source: {xmesh::scale::Source::None, xmesh::scale::Source::Distance,
            xmesh::scale::Source::Reference, xmesh::scale::Source::Marker, xmesh::scale::Source::Poses})
        EXPECT_EQ(xmesh::scale::source_named(xmesh::scale::source_name(source)), source);
    EXPECT_EQ(xmesh::scale::source_name(xmesh::scale::Source::None), "unscaled");
    EXPECT_EQ(xmesh::scale::source_named("guess"), xmesh::scale::Source::None);
}

/* ------------------------------ Segments ---------------------------- */
TEST(Scale, OneMeasure) {
    const std::vector<xmesh::scale::Segment> segments = {{{0, 0, 0}, {2, 0, 0}, 0.5}};
    const std::optional<xmesh::scale::Estimate> estimate = xmesh::scale::from_segments(segments);

    ASSERT_TRUE(estimate.has_value());
    EXPECT_DOUBLE_EQ(estimate->factor, 0.25);
    EXPECT_EQ(estimate->measures, 1u);
    EXPECT_NEAR(estimate->residual, 0.0, 1e-12);
}

TEST(Scale, SeveralMeasuresTellTheirGap) {
    const std::vector<xmesh::scale::Segment> segments = {{{0, 0, 0}, {1, 0, 0}, 1.0}, {{0, 0, 0}, {0, 1, 0}, 1.1}, {{0, 0, 0}, {0, 0, 0}, 5}};
    const std::optional<xmesh::scale::Estimate> estimate = xmesh::scale::from_segments(segments);

    ASSERT_TRUE(estimate.has_value());
    EXPECT_EQ(estimate->measures, 2u);
    EXPECT_NEAR(estimate->factor, 1.05, 1e-12);
    EXPECT_NEAR(estimate->residual, 0.05, 1e-12);
}

TEST(Scale, NoUsableMeasure) {
    const std::vector<xmesh::scale::Segment> segments = {{{1, 1, 1}, {1, 1, 1}, 1.0}, {{0, 0, 0}, {1, 0, 0}, 0}};

    EXPECT_FALSE(xmesh::scale::from_segments(segments).has_value());
    EXPECT_FALSE(xmesh::scale::from_segments({}).has_value());
}

/* ----------------------------- Reference ---------------------------- */
TEST(Scale, LongerSidesAreTheWidth) {
    const std::vector<xmesh::geometry::Vec3> corners = {{0, 0, 0}, {0, 1, 0}, {3, 1, 0}, {3, 0, 0}};
    const std::vector<xmesh::scale::Segment> segments = xmesh::scale::reference_segments(corners, xmesh::scale::reference_named("card"));

    ASSERT_EQ(segments.size(), 4u);
    EXPECT_DOUBLE_EQ(segments[0].length, 0.05398);
    EXPECT_DOUBLE_EQ(segments[1].length, 0.08560);
}

TEST(Scale, ReferenceRefusals) {
    const std::vector<xmesh::geometry::Vec3> three = {{0, 0, 0}, {0, 1, 0}, {3, 1, 0}};

    EXPECT_EQ(tests::tools::code_of([] {(void)xmesh::scale::reference_named("coin");}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::scale::reference_segments(three, xmesh::scale::reference_named("a4"));}),
        utils::exception::InternalCode::InvalidArgument);
}

/* ------------------------------- Poses ------------------------------ */
// Cameras at the given centres, looking along z
static std::vector<xmesh::recon::View> cameras(const std::vector<xmesh::geometry::Vec3>& centres)
{
    std::vector<xmesh::recon::View> views;

    for (std::size_t i = 0; i < centres.size(); ++i) {
        xmesh::recon::View view;
        view.name = std::to_string(i) + ".jpg";
        view.translation = centres[i] * -1.0;
        views.push_back(view);
    }
    return views;
}

TEST(Scale, FromThePositionsOfThePhone) {
    const std::vector<xmesh::recon::View> views = cameras({{0, 0, 0}, {1, 0, 0}, {0, 0, 1}, {1, 0, 1}});
    const std::map<std::string, xmesh::geometry::Vec3> poses = {
        {"0.jpg", {0, 0, 0}}, {"1.jpg", {3, 0, 0}}, {"2.jpg", {0, 0, 3}}, {"3.jpg", {3, 0, 3}},
    };
    const std::optional<std::pair<xmesh::geometry::Similarity, xmesh::scale::Estimate>> found = xmesh::scale::from_poses(views, poses);

    ASSERT_TRUE(found.has_value());
    EXPECT_NEAR(found->first.scale, 3.0, 1e-6);
    EXPECT_EQ(found->second.source, xmesh::scale::Source::Poses);
    EXPECT_EQ(found->second.measures, 4u);
    EXPECT_NEAR(found->second.residual, 0.0, 1e-6);
}

TEST(Scale, TooFewPositions) {
    const std::vector<xmesh::recon::View> views = cameras({{0, 0, 0}, {1, 0, 0}, {0, 0, 1}});

    EXPECT_FALSE(xmesh::scale::from_poses(views, {{"0.jpg", {0, 0, 0}}, {"1.jpg", {1, 0, 0}}}).has_value());
}

TEST(Scale, UprightTurnsTheTopOfTheCamerasUp) {
    // y goes down in a camera: without rotation the top of the photos is -y
    const xmesh::geometry::Similarity turned = xmesh::scale::upright(cameras({{0, 0, 0}}));
    const xmesh::geometry::Vec3 up = turned.rotation * xmesh::geometry::Vec3{0, -1, 0};

    EXPECT_NEAR(up.y, 1.0, 1e-9);
    EXPECT_NEAR((xmesh::scale::upright({}).rotation * xmesh::geometry::Vec3{0, 1, 0}).y, 1.0, 1e-9);
}
