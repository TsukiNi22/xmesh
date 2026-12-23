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
##  @file engines.cpp

File Description:
##  Unit tests of the engines: the steps they plan
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/recon/engines.hpp"
#include "tools/TempDir.hpp"
#include "tools/errors.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <string>
#include <vector>

static const xmesh::recon::Workspace SPACE = {"images", "masks", "work"};

static std::vector<std::string> names(const std::vector<xmesh::recon::Step>& steps)
{
    std::vector<std::string> result;

    for (const xmesh::recon::Step& step: steps)
        result.push_back(step.name);
    return result;
}

static bool has(const xmesh::recon::Step& step, const std::string& argument)
{
    return std::find(step.arguments.begin(), step.arguments.end(), argument) != step.arguments.end();
}

/* ------------------------------ Quality ----------------------------- */
TEST(Engines, Quality) {
    xmesh::recon::Options options;

    EXPECT_EQ(xmesh::recon::image_size(options), 2000u);
    options.quality = xmesh::recon::Quality::Preview;
    EXPECT_EQ(xmesh::recon::image_size(options), 1200u);
    options.maxImageSize = 800;
    EXPECT_EQ(xmesh::recon::image_size(options), 800u);
    EXPECT_EQ(xmesh::recon::quality_named(xmesh::recon::quality_name(xmesh::recon::Quality::High)), xmesh::recon::Quality::High);
    EXPECT_EQ(tests::tools::code_of([] {(void)xmesh::recon::quality_named("ultra");}), utils::exception::InternalCode::InvalidArgument);
}

/* ------------------------------- Plans ------------------------------ */
TEST(Engines, ByName) {
    for (const char* name: {"colmap", "openmvs", "colmap-dense", "alicevision", "brush"})
        EXPECT_EQ(xmesh::recon::make_engine(name, {})->name(), name);
    EXPECT_EQ(tests::tools::code_of([] {(void)xmesh::recon::make_engine("magic", {});}), utils::exception::InternalCode::InvalidArgument);
}

TEST(Engines, ColmapOptionsOfBothGenerations) {
    xmesh::recon::Toolbox tools;
    const xmesh::recon::Options options;

    EXPECT_TRUE(has(xmesh::recon::make_colmap_poses(tools)->plan(SPACE, options).front(), "--FeatureExtraction.use_gpu"));
    tools.renamedOptions = false;
    EXPECT_TRUE(has(xmesh::recon::make_colmap_poses(tools)->plan(SPACE, options).front(), "--SiftExtraction.use_gpu"));
}

TEST(Engines, VideoFramesAreMatchedInOrder) {
    xmesh::recon::Options options;

    options.sequential = true;
    options.masks = true;

    const std::vector<xmesh::recon::Step> steps = xmesh::recon::make_colmap_poses({})->plan(SPACE, options);

    EXPECT_TRUE(has(steps[0], "--ImageReader.mask_path"));
    EXPECT_TRUE(has(steps[1], "sequential_matcher"));
}

TEST(Engines, OpenMvsRefinesAtHighQualityOnly) {
    xmesh::recon::Options options;

    EXPECT_EQ(names(xmesh::recon::make_openmvs({})->plan(SPACE, options)),
        (std::vector<std::string>{"openmvs-convert", "openmvs-densify", "openmvs-mesh", "openmvs-texture"}));
    options.quality = xmesh::recon::Quality::High;
    EXPECT_EQ(xmesh::recon::make_openmvs({})->plan(SPACE, options).size(), 5u);
}

TEST(Engines, WithoutGpu) {
    xmesh::recon::Options options;

    options.gpu = false;
    EXPECT_TRUE(has(xmesh::recon::make_openmvs({})->plan(SPACE, options)[1], "--cuda-device"));
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::recon::make_colmap_dense({})->plan(SPACE, options);}),
        utils::exception::InternalCode::GpuUnavailable);
}

TEST(Engines, ConfiguredPrograms) {
    xmesh::recon::Toolbox tools;

    tools.programs["colmap"] = "/opt/colmap";
    EXPECT_EQ(xmesh::recon::make_colmap_poses(tools)->plan(SPACE, {}).front().program, "/opt/colmap");
}

TEST(Engines, BrushTakesTheUndistortedDataset) {
    xmesh::recon::Options options;

    options.splatSteps = 500;

    const std::vector<xmesh::recon::Step> steps = xmesh::recon::make_brush({})->plan(SPACE, options);

    ASSERT_EQ(steps.size(), 1u);
    EXPECT_EQ(steps[0].name, "brush-train");
    EXPECT_TRUE(has(steps[0], SPACE.dense().string()));
    EXPECT_TRUE(has(steps[0], "500"));
    EXPECT_EQ(steps[0].output, SPACE.splat() / "splat.ply");
}

/* ------------------------- keep_largest_model ----------------------- */
TEST(Engines, KeepsTheLargestModel) {
    const tests::tools::TempDir folder;

    tests::tools::put(folder / "0" / "images.bin", "a");
    tests::tools::put(folder / "1" / "images.bin", "a much larger model");
    xmesh::recon::keep_largest_model(folder.path());
    EXPECT_EQ(tests::tools::content(folder / "0" / "images.bin"), "a much larger model");
    EXPECT_EQ(tests::tools::content(folder / "1" / "images.bin"), "a");
}
