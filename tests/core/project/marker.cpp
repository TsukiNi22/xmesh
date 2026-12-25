/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file marker.cpp

File Description:
##  Unit tests of the scale a printed marker gives to a built model
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/capture/Capture.hpp"
#include "xmesh/core/project/build.hpp"
#include "tools/markers.hpp"
#include "tools/TempDir.hpp"
#include "tools/errors.hpp"
#include "tools/meshes.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>
#include <array>
#include <map>

/* ------------------------------ Model ------------------------------- */
// <x, y> of the camera centres: all look the same way at a marker of 0.5 model units, 2 units away
static const std::array<std::array<double, 2>, 5> CENTRES = {{{0, 0}, {0.2, 0}, {-0.2, 0}, {0, 0.2}, {0, -0.2}}};

// A built model and the photos its cameras took, with the marker in them or not
static xmesh::project::Project built(const tests::tools::TempDir& root, const bool marker)
{
    xmesh::project::Project project = xmesh::project::create_project(root.path(), "cup", xmesh::capture::Mode::Object);
    const xmesh::recon::Workspace space = project.workspace();
    std::string images;

    for (std::size_t i = 0; i < CENTRES.size(); ++i) {
        const std::string name = std::to_string(i) + ".png";
        const double x = -CENTRES[i][0]; // translation of the camera
        const double y = -CENTRES[i][1];

        images += std::to_string(i + 1) + " 1 0 0 0 " + std::to_string(x) + " " + std::to_string(y) + " 0 1 " + name + "\n\n";
        tests::tools::photograph(space.dense() / "images" / name, 640, 480, {320 + 250 * x, 240 + 250 * y, marker ? 125.0 : 0.0, 0, 0});
    }
    tests::tools::put(space.text() / "cameras.txt", "1 PINHOLE 640 480 500 500 320 240\n");
    tests::tools::put(space.text() / "images.txt", images);
    project.saveModel(tests::tools::cube());
    return project;
}

/* ---------------------------- Priorities ---------------------------- */
TEST(MarkerScale, WinsOverThePositionsOfThePhone) {
    tests::tools::TempDir root;
    xmesh::project::Project project = built(root, true);
    std::map<std::string, xmesh::geometry::Vec3> poses;

    // The phone says 3 metres a unit, the marker of 100 mm says 0.2
    for (std::size_t i = 0; i < CENTRES.size(); ++i)
        poses[std::to_string(i) + ".png"] = {3 * CENTRES[i][0], 3 * CENTRES[i][1], 0};
    xmesh::capture::write_poses(project.capture(), poses);
    tests::tools::put(project.captureFolder() / "scale.json", "{\"marker_mm\": 100}");
    (void)xmesh::project::orient(project);
    EXPECT_EQ(project.estimate().source, xmesh::scale::Source::Marker);
    EXPECT_NEAR(project.estimate().factor, 0.2, 0.002);
}

TEST(MarkerScale, GivesTheScaleWhenAsked) {
    tests::tools::TempDir root;
    xmesh::project::Project project = built(root, true);

    (void)xmesh::project::set_marker(project, 100);
    EXPECT_EQ(project.estimate().source, xmesh::scale::Source::Marker);
    EXPECT_NEAR(project.estimate().factor, 0.2, 0.002);
}

TEST(MarkerScale, NotFoundIsAnErrorAndKeepsTheScale) {
    tests::tools::TempDir root;
    xmesh::project::Project project = built(root, false);

    (void)project.rescale(std::vector<xmesh::scale::Segment>{{{0, 0, 0}, {1, 0, 0}, 0.5}}, xmesh::scale::Source::Distance);
    EXPECT_EQ(tests::tools::code_of([&] {xmesh::project::set_marker(project, 100);}), utils::exception::InternalCode::InvalidAction);
    EXPECT_EQ(project.estimate().source, xmesh::scale::Source::Distance);
    EXPECT_NEAR(project.estimate().factor, 0.5, 1e-9);
}
