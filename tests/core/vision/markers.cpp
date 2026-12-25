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
##  @file markers.cpp

File Description:
##  Unit tests of the reading of printed markers
\**************************************************************/

#include "xmesh/core/vision/vision.hpp"
#include "tools/markers.hpp"
#include "tools/TempDir.hpp"
#include <gtest/gtest.h>
#include <vector>
#include <cmath>

/* ------------------------------ Corners ----------------------------- */
// A side read too short makes every size of the model too large by as much
TEST(Markers, SideAndCentreOfASoftPhoto) {
    const std::vector<tests::tools::Print> prints = {
        {160.0, 160.0, 120, 0.0, 0}, {160.25, 160.6, 120, 0.12, 0}, {159.7, 160.4, 120, 0.35, 0},
    };
    tests::tools::TempDir root;

    for (const tests::tools::Print& print: prints) {
        tests::tools::photograph(root / "photo.png", 320, 320, print);

        const std::vector<xmesh::vision::Marker> markers = xmesh::vision::find_markers(root / "photo.png");

        ASSERT_EQ(markers.size(), 1u);

        double side = 0;
        double x = 0;
        double y = 0;

        for (std::size_t c = 0; c < 4; ++c) {
            const std::array<double, 2>& a = markers.front().corners[c];
            const std::array<double, 2>& b = markers.front().corners[(c + 1) % 4];

            side += std::hypot(b[0] - a[0], b[1] - a[1]) / 4;
            x += a[0] / 4;
            y += a[1] / 4;
        }
        EXPECT_NEAR(side, print.side, print.side * 0.003) << "angle " << print.angle;
        EXPECT_LT(std::hypot(x - print.x, y - print.y), 0.1) << "angle " << print.angle;
    }
}
