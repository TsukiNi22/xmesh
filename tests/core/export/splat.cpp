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
##  @file splat.cpp

File Description:
##  Unit tests of the gaussian splats: read, moved, written & turned into points
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/export/formats.hpp"
#include "xmesh/core/export/splat.hpp"
#include "tools/TempDir.hpp"
#include "tools/errors.hpp"
#include "tools/meshes.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>
#include <cmath>

// A solid splat, then a faint larger one
static std::vector<xmesh::io::Splat> two(void)
{
    xmesh::io::Splat solid;
    xmesh::io::Splat faint;

    solid.position = {1, 2, 3};
    solid.scale = {0.1, 0.2, 0.3};
    solid.color = {1.0, 0.5, 0.0};
    solid.opacity = 0.9;
    faint.position = {-1, 0, 0};
    faint.scale = {1.0, 1.0, 1.0};
    faint.opacity = 0.001;
    return {solid, faint};
}

/* -------------------------------- PLY ------------------------------- */
TEST(Splats, PlyRoundTrip) {
    const std::vector<xmesh::io::Splat> read = xmesh::io::read_splat_ply(xmesh::io::write_splat_ply(two()));

    ASSERT_EQ(read.size(), 2u);
    EXPECT_NEAR(read[0].position.z, 3.0, 1e-6);
    EXPECT_NEAR(read[0].scale[1], 0.2, 1e-6);
    EXPECT_NEAR(read[0].color[1], 0.5, 1e-6);
    EXPECT_NEAR(read[0].opacity, 0.9, 1e-6);
    EXPECT_NEAR(read[0].rotation[0], 1.0, 1e-6);
}

TEST(Splats, RefusesWhatIsNotSplats) {
    EXPECT_EQ(tests::tools::code_of([] {(void)xmesh::io::read_splat_ply(xmesh::io::write_ply(tests::tools::cube()));}),
        utils::exception::InternalCode::Codec);
    EXPECT_EQ(tests::tools::code_of([] {(void)xmesh::io::read_splat_ply(xmesh::io::write_splat_ply({}));}),
        utils::exception::InternalCode::Empty);
}

/* ------------------------------- Moved ------------------------------ */
TEST(Splats, Moved) {
    std::vector<xmesh::io::Splat> splats = two();
    const xmesh::geometry::Similarity motion = {2.0, xmesh::geometry::rotation_between({1, 0, 0}, {0, 1, 0}), {0, 0, 1}};

    xmesh::io::move_splats(splats, motion);
    EXPECT_NEAR(splats[0].position.x, -4.0, 1e-9);
    EXPECT_NEAR(splats[0].position.y, 2.0, 1e-9);
    EXPECT_NEAR(splats[0].position.z, 7.0, 1e-9);
    EXPECT_NEAR(splats[0].scale[2], 0.6, 1e-9);
    EXPECT_NEAR(splats[0].rotation[0], std::sqrt(0.5), 1e-9);
    EXPECT_NEAR(splats[0].rotation[3], std::sqrt(0.5), 1e-9);
}

/* ------------------------------ Written ----------------------------- */
TEST(Splats, WebLayoutPutsTheVisibleFirst) {
    std::vector<xmesh::io::Splat> splats = two();

    splats[1].scale = {0.01, 0.01, 0.01};
    std::swap(splats[0], splats[1]);

    const std::string data = xmesh::io::write_splat(splats);

    ASSERT_EQ(data.size(), 64u);
    EXPECT_EQ(static_cast<unsigned char>(data[24]), 255u); // red of the solid one
    EXPECT_EQ(static_cast<unsigned char>(data[26]), 0u);
}

TEST(Splats, Saved) {
    const tests::tools::TempDir folder;

    xmesh::io::save_splats(two(), folder / "cup.splat");
    xmesh::io::save_splats(two(), folder / "cup.ply");
    EXPECT_EQ(xmesh::io::load_splats(folder / "cup.ply").size(), 2u);
    EXPECT_EQ(tests::tools::code_of([&] {xmesh::io::save_splats(two(), folder / "cup.splat");}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_FALSE(tests::tools::code_of([&] {xmesh::io::save_splats(two(), folder / "cup.splat", true);}).has_value());
    EXPECT_EQ(tests::tools::code_of([&] {xmesh::io::save_splats(two(), folder / "cup.glb");}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::io::load_splats(folder / "nothing.ply");}), utils::exception::InternalCode::Read);
}

/* ------------------------------ Points ------------------------------ */
TEST(Splats, PointsOfTheVisibleOnes) {
    const xmesh::mesh::Mesh cloud = xmesh::io::splat_points(two(), true);

    ASSERT_EQ(cloud.positions.size(), 1u);
    ASSERT_EQ(cloud.colors.size(), 1u);
    EXPECT_TRUE(cloud.scaled);
    EXPECT_TRUE(cloud.triangles.empty());
    EXPECT_EQ(cloud.colors[0], (xmesh::mesh::Color{255, 128, 0}));
}
