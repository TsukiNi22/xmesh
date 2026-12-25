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
#include <numbers>
#include <vector>
#include <string>
#include <array>
#include <cmath>
#include <map>

/* ------------------------------ Warnings ---------------------------- */
// Whether one of the warnings holds `part`
static bool told(const std::vector<std::string>& warnings, const std::string& part)
{
    for (const std::string& warning: warnings)
        if (warning.find(part) != std::string::npos) return true;
    return false;
}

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
    ASSERT_EQ(estimate->warnings.size(), 1u);
    EXPECT_TRUE(told(estimate->warnings, "the measures disagree by"));
    EXPECT_TRUE(told(estimate->warnings, "over 1 %"));
}

TEST(Scale, MeasuresThatAgreeStayQuiet) {
    const std::vector<xmesh::scale::Segment> segments = {{{0, 0, 0}, {1, 0, 0}, 1.0}, {{0, 0, 0}, {0, 2, 0}, 2.01}};
    const std::optional<xmesh::scale::Estimate> estimate = xmesh::scale::from_segments(segments);

    ASSERT_TRUE(estimate.has_value());
    EXPECT_TRUE(estimate->warnings.empty());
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

TEST(Scale, ObjectCornersOffItsShape) {
    const xmesh::scale::Reference card = xmesh::scale::reference_named("card");
    std::vector<xmesh::geometry::Vec3> corners = {{0, 0, 0}, {0.856, 0, 0}, {0.856, 0.5398, 0}, {0, 0.5398, 0}};
    const std::optional<xmesh::scale::Estimate> clean
        = xmesh::scale::from_segments(xmesh::scale::reference_segments(corners, card), xmesh::scale::Source::Reference);

    ASSERT_TRUE(clean.has_value());
    EXPECT_TRUE(clean->warnings.empty());

    corners[2] = {0.886, 0.5698, 0}; // a corner clicked beside its place
    const std::optional<xmesh::scale::Estimate> off
        = xmesh::scale::from_segments(xmesh::scale::reference_segments(corners, card), xmesh::scale::Source::Reference);

    ASSERT_TRUE(off.has_value());
    EXPECT_TRUE(told(off->warnings, "off the shape of the object"));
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

// `count` cameras on a circle of radius 1, not all at the same height
static std::vector<xmesh::geometry::Vec3> circle(const std::size_t count)
{
    std::vector<xmesh::geometry::Vec3> centres;

    for (std::size_t i = 0; i < count; ++i) {
        const double angle = 2 * std::numbers::pi * static_cast<double>(i) / static_cast<double>(count);

        centres.push_back({std::cos(angle), 0.1 * static_cast<double>(i % 3), std::sin(angle)});
    }
    return centres;
}

// The phone saw each camera `metres` times as far, except the first ones which `jumped`
static std::pair<xmesh::geometry::Similarity, xmesh::scale::Estimate> phone(const std::size_t count, const double metres,
    const std::vector<xmesh::geometry::Vec3>& jumped = {})
{
    const std::vector<xmesh::geometry::Vec3> centres = circle(count);
    std::map<std::string, xmesh::geometry::Vec3> poses;

    for (std::size_t i = 0; i < count; ++i)
        poses[std::to_string(i) + ".jpg"] = centres[i] * metres + (i < jumped.size() ? jumped[i] : xmesh::geometry::Vec3{});
    return xmesh::scale::from_poses(cameras(centres), poses).value();
}

TEST(Scale, EnoughPositionsStayQuiet) {
    EXPECT_TRUE(phone(12, 1.0).second.warnings.empty());
    // One drifted position of 16 is left out and not worth a word
    EXPECT_TRUE(phone(16, 1.0, {{3, 0, 0}}).second.warnings.empty());
}

TEST(Scale, FewPositionsAreTold) {
    const std::vector<std::string> warnings = phone(6, 1.0).second.warnings;

    ASSERT_EQ(warnings.size(), 1u);
    EXPECT_TRUE(told(warnings, "6 phone positions only, under 10"));
}

TEST(Scale, ASmallWalkIsTold) {
    const std::vector<std::string> warnings = phone(12, 0.1).second.warnings;

    ASSERT_EQ(warnings.size(), 1u);
    EXPECT_TRUE(told(warnings, "under 0.50 m"));
}

TEST(Scale, PositionsThatJumpedAreLeftOutAndTold) {
    const auto [similarity, estimate] = phone(16, 2.0, {{3, 0, 0}, {0, 4, 0}, {0, 0, -5}, {2, 2, 2}});

    EXPECT_NEAR(similarity.scale, 2.0, 1e-6);
    EXPECT_EQ(estimate.measures, 12u);
    ASSERT_EQ(estimate.warnings.size(), 1u);
    EXPECT_TRUE(told(estimate.warnings, "4 of 16 phone positions left out (25 %, over 20 %)"));
}

/* ------------------------------ Marker ------------------------------ */
// Cameras of 500 px of focal length side by side, looking at z
static std::vector<xmesh::recon::View> lenses(const std::size_t count)
{
    static const std::array<std::array<double, 2>, 5> places = {{{0, 0}, {0.2, 0}, {-0.2, 0}, {0, 0.2}, {0, -0.2}}};
    std::vector<xmesh::recon::View> views;

    for (std::size_t i = 0; i < count; ++i) {
        xmesh::recon::View view;
        view.name = std::to_string(i) + ".jpg";
        view.translation = {-places[i][0], -places[i][1], 0};
        view.fx = view.fy = 500;
        view.cx = 320;
        view.cy = 240;
        views.push_back(view);
    }
    return views;
}

// Marker 0 of `width` x `height` model units, 2 units away, as each view shows it
static std::map<int, std::vector<xmesh::scale::Sighting>> sightings(const std::vector<xmesh::recon::View>& views,
    const double width, const double height)
{
    const std::array<std::array<double, 2>, 4> corners = {{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}};
    std::map<int, std::vector<xmesh::scale::Sighting>> seen;

    for (const xmesh::recon::View& view: views) {
        xmesh::scale::Sighting sighting{&view, {}};

        for (std::size_t c = 0; c < 4; ++c)
            sighting.corners[c] = {view.fx * (corners[c][0] * width / 2 + view.translation.x) / 2 + view.cx,
                view.fy * (corners[c][1] * height / 2 + view.translation.y) / 2 + view.cy};
        seen[0].push_back(sighting);
    }
    return seen;
}

TEST(Scale, AGoodMarkerStaysQuiet) {
    const std::vector<xmesh::recon::View> views = lenses(5);
    const xmesh::scale::MarkerSides sides = xmesh::scale::marker_sides(sightings(views, 0.5, 0.5), 0.1);
    const std::optional<xmesh::scale::Estimate> estimate = xmesh::scale::from_segments(sides.segments, xmesh::scale::Source::Marker);

    EXPECT_TRUE(sides.warnings.empty());
    ASSERT_EQ(sides.segments.size(), 4u);
    ASSERT_TRUE(estimate.has_value());
    EXPECT_NEAR(estimate->factor, 0.2, 1e-6);
}

TEST(Scale, AMarkerOnTooFewPhotosIsNotUsed) {
    const std::vector<xmesh::recon::View> views = lenses(3);
    const xmesh::scale::MarkerSides sides = xmesh::scale::marker_sides(sightings(views, 0.5, 0.5), 0.1);

    EXPECT_TRUE(sides.segments.empty());
    ASSERT_EQ(sides.warnings.size(), 1u);
    EXPECT_TRUE(told(sides.warnings, "seen well on 3 of 3 photos, 4 needed"));
    // A single photo: as often a false reading, nothing to say
    EXPECT_TRUE(xmesh::scale::marker_sides(sightings(lenses(1), 0.5, 0.5), 0.1).warnings.empty());
}

TEST(Scale, APhotoThatDisagreesIsNotUsed) {
    const std::vector<xmesh::recon::View> views = lenses(5);
    std::map<int, std::vector<xmesh::scale::Sighting>> seen = sightings(views, 0.5, 0.5);

    for (std::array<double, 2>& corner: seen[0][0].corners)
        corner = {corner[0] + 30, corner[1] + 30};

    const xmesh::scale::MarkerSides sides = xmesh::scale::marker_sides(seen, 0.1);

    EXPECT_TRUE(sides.warnings.empty());
    ASSERT_EQ(sides.segments.size(), 4u);
    EXPECT_NEAR((sides.segments[0].b - sides.segments[0].a).length(), 0.5, 1e-6);
}

TEST(Scale, ASmallOrBentMarkerIsTold) {
    const std::vector<xmesh::recon::View> views = lenses(5);
    const xmesh::scale::MarkerSides small = xmesh::scale::marker_sides(sightings(views, 0.2, 0.2), 0.1);
    const xmesh::scale::MarkerSides uneven = xmesh::scale::marker_sides(sightings(views, 0.5, 0.52), 0.1);

    ASSERT_EQ(small.warnings.size(), 1u);
    EXPECT_TRUE(told(small.warnings, "50 px wide on the photos, under 60 px"));
    ASSERT_EQ(uneven.warnings.size(), 1u);
    EXPECT_TRUE(told(uneven.warnings, "differ by 3.9 %, over 1 %"));
}

TEST(Scale, UprightTurnsTheTopOfTheCamerasUp) {
    // y goes down in a camera: without rotation the top of the photos is -y
    const xmesh::geometry::Similarity turned = xmesh::scale::upright(cameras({{0, 0, 0}}));
    const xmesh::geometry::Vec3 up = turned.rotation * xmesh::geometry::Vec3{0, -1, 0};

    EXPECT_NEAR(up.y, 1.0, 1e-9);
    EXPECT_NEAR((xmesh::scale::upright({}).rotation * xmesh::geometry::Vec3{0, 1, 0}).y, 1.0, 1e-9);
}
