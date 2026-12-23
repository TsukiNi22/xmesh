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
##  @file Orbit.cpp

File Description:
##  Unit tests of the orbiting camera of the viewer
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/ui/gui/Orbit.hpp"
#include "tools/meshes.hpp"
#include <gtest/gtest.h>
#include <cmath>

/* ------------------------------- Orbit ------------------------------ */
TEST(Orbit, TheCentreOfTheModelIsInTheMiddle) {
    xmesh::ui::Orbit orbit;

    orbit.fit(xmesh::mesh::bounds(tests::tools::cube()));

    const std::optional<xmesh::ui::Pixel> pixel = orbit.project({0, 0, 0}, 800, 600);

    ASSERT_TRUE(pixel.has_value());
    EXPECT_NEAR(pixel->first, 400, 1e-6);
    EXPECT_NEAR(pixel->second, 300, 1e-6);
}

TEST(Orbit, RayAndProjectionAgree) {
    xmesh::ui::Orbit orbit;

    orbit.fit(xmesh::mesh::bounds(tests::tools::cube()));
    orbit.turn(40, -25);

    const xmesh::geometry::Vec3 point = orbit.eye() + orbit.ray({100, 500}, 800, 600) * 2.0;
    const std::optional<xmesh::ui::Pixel> pixel = orbit.project(point, 800, 600);

    ASSERT_TRUE(pixel.has_value());
    EXPECT_NEAR(pixel->first, 100, 1e-6);
    EXPECT_NEAR(pixel->second, 500, 1e-6);
}

TEST(Orbit, BehindTheCameraAndLimits) {
    xmesh::ui::Orbit orbit;

    orbit.fit(xmesh::mesh::bounds(tests::tools::cube()));
    EXPECT_FALSE(orbit.project(orbit.eye() * 2.0, 800, 600).has_value());
    orbit.turn(0, 1e6); // never over the pole
    orbit.zoom(0); // never on the target
    EXPECT_GT(orbit.eye().length(), 0.0);
    EXPECT_TRUE(std::isfinite(orbit.camera()[0]));
    EXPECT_TRUE(std::isfinite(orbit.projection(0, 0)[0]));
}
