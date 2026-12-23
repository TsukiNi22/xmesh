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
##  @file formats.cpp

File Description:
##  Unit tests of the mesh formats: PLY, OBJ, STL & GLB
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/export/formats.hpp"
#include "tools/TempDir.hpp"
#include "tools/errors.hpp"
#include "tools/meshes.hpp"
#include <gtest/gtest.h>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <cmath>

/* -------------------------------- PLY ------------------------------- */
TEST(Ply, RoundTripKeepsTheShape) {
    xmesh::mesh::Mesh mesh = tests::tools::cube(2.0);

    mesh.colors.assign(mesh.positions.size(), {10, 20, 30});

    const xmesh::mesh::Mesh read = xmesh::io::read_ply(xmesh::io::write_ply(mesh));

    ASSERT_EQ(read.positions.size(), mesh.positions.size());
    ASSERT_EQ(read.triangles.size(), mesh.triangles.size());
    ASSERT_TRUE(read.colored());
    EXPECT_EQ(read.colors[0], (xmesh::mesh::Color{10, 20, 30}));
    EXPECT_NEAR(xmesh::mesh::bounds(read).size().x, 2.0, 1e-6);
}

TEST(Ply, RefusesWhatItDoesNotRead) {
    EXPECT_EQ(tests::tools::code_of([] {(void)xmesh::io::read_ply("solid nothing");}), utils::exception::InternalCode::Codec);
    EXPECT_EQ(tests::tools::code_of([] {(void)xmesh::io::read_ply("ply\nformat binary_big_endian 1.0\nend_header\n");}),
        utils::exception::InternalCode::Codec);
    EXPECT_EQ(tests::tools::code_of([] {
        (void)xmesh::io::read_ply("ply\nformat ascii 1.0\nelement vertex 4000000000\nproperty float x\nend_header\n");
    }), utils::exception::InternalCode::Codec);
}

/* -------------------------------- OBJ ------------------------------- */
TEST(Obj, RoundTripWithoutTexture) {
    const std::vector<xmesh::io::NamedFile> files = xmesh::io::write_obj(tests::tools::cube(), "cube");

    ASSERT_EQ(files.size(), 1u);
    EXPECT_TRUE(files[0].data.starts_with("# xmesh, unscaled\n"));

    const xmesh::mesh::Mesh read = xmesh::io::read_obj(files[0].data);

    EXPECT_EQ(read.positions.size(), 8u);
    EXPECT_EQ(read.triangles.size(), 12u);
}

TEST(Obj, TexturedMeshWritesItsMaterial) {
    xmesh::mesh::Mesh mesh = tests::tools::cube();

    mesh.textures = {{"skin", "\x89PNG\r\n"}};
    mesh.uvs.assign(mesh.triangles.size() * 3, {0.5F, 0.5F});
    mesh.materials.assign(mesh.triangles.size(), 0);
    mesh.scaled = true;

    const std::vector<xmesh::io::NamedFile> files = xmesh::io::write_obj(mesh, "cube");

    ASSERT_EQ(files.size(), 3u);
    EXPECT_EQ(files[1].name, "cube.mtl");
    EXPECT_EQ(files[2].name, "cube_0.png");
    EXPECT_TRUE(files[0].data.starts_with("# xmesh, scaled\n"));
}

TEST(Obj, RefusesAMissingPoint) {
    EXPECT_EQ(tests::tools::code_of([] {(void)xmesh::io::read_obj("v 0 0 0\nf 1 2 3\n");}), utils::exception::InternalCode::Codec);
}

/* -------------------------------- STL ------------------------------- */
TEST(Stl, ScaledIsInMillimetres) {
    xmesh::mesh::Mesh mesh = tests::tools::cube(0.02);

    mesh.scaled = true;

    const std::string stl = xmesh::io::write_stl(mesh);
    std::uint32_t count = 0;
    float x = 0;

    ASSERT_EQ(stl.size(), 84u + 50u * 12u);
    std::memcpy(&count, stl.data() + 80, sizeof(count));
    std::memcpy(&x, stl.data() + 84 + 12, sizeof(x)); // first point, after the normal
    EXPECT_EQ(count, 12u);
    EXPECT_NEAR(std::abs(x), 10.0F, 1e-4);
    EXPECT_TRUE(stl.starts_with("xmesh "));
}

TEST(Stl, UnscaledIsMarkedAndUntouched) {
    const std::string stl = xmesh::io::write_stl(tests::tools::cube(2.0));
    float x = 0;

    std::memcpy(&x, stl.data() + 84 + 12, sizeof(x));
    EXPECT_NEAR(std::abs(x), 1.0F, 1e-6);
    EXPECT_TRUE(stl.starts_with("xmesh unscaled"));
}

/* -------------------------------- GLB ------------------------------- */
TEST(Glb, ContainerAndScaleMark) {
    const std::string glb = xmesh::io::write_glb(tests::tools::cube());
    std::uint32_t version = 0;
    std::uint32_t length = 0;

    ASSERT_GT(glb.size(), 20u);
    EXPECT_TRUE(glb.starts_with("glTF"));
    std::memcpy(&version, glb.data() + 4, sizeof(version));
    std::memcpy(&length, glb.data() + 8, sizeof(length));
    EXPECT_EQ(version, 2u);
    EXPECT_EQ(length, glb.size());
    EXPECT_NE(glb.find("model (unscaled)"), std::string::npos);
}

/* ------------------------------- Files ------------------------------ */
TEST(Files, Units) {
    EXPECT_DOUBLE_EQ(xmesh::io::unit_factor(xmesh::io::unit_named("mm")), 1000.0);
    EXPECT_DOUBLE_EQ(xmesh::io::unit_factor(xmesh::io::unit_named("cm")), 100.0);
    EXPECT_DOUBLE_EQ(xmesh::io::unit_factor(xmesh::io::unit_named("m")), 1.0);
    EXPECT_EQ(tests::tools::code_of([] {(void)xmesh::io::unit_named("inch");}), utils::exception::InternalCode::InvalidArgument);
}

TEST(Files, SaveNeverReplacesUnasked) {
    const tests::tools::TempDir folder;
    const xmesh::mesh::Mesh mesh = tests::tools::cube();

    EXPECT_EQ(xmesh::io::save_mesh(mesh, folder / "cube.stl").size(), 1u);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::io::save_mesh(mesh, folder / "cube.stl");}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_NO_THROW((void)xmesh::io::save_mesh(mesh, folder / "cube.stl", std::nullopt, true));
}

TEST(Files, LoadByExtension) {
    const tests::tools::TempDir folder;

    (void)xmesh::io::save_mesh(tests::tools::cube(), folder / "cube.ply");
    EXPECT_EQ(xmesh::io::load_mesh(folder / "cube.ply").triangles.size(), 12u);
    tests::tools::put(folder / "cube.abc", "?");
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::io::load_mesh(folder / "cube.abc");}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::io::load_mesh(folder / "none.ply");}), utils::exception::InternalCode::Read);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::io::save_mesh(tests::tools::cube(), folder / "cube.abc", std::nullopt, true);}),
        utils::exception::InternalCode::InvalidArgument);
}
