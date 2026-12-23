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
##  @file build.cpp

File Description:
##  Unit tests of the build of a model, the engines replaced by a fake
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/export/formats.hpp"
#include "xmesh/core/project/build.hpp"
#include "xmesh/core/export/splat.hpp"
#include "x/app/job/Job.hpp"
#include "tools/TempDir.hpp"
#include "tools/errors.hpp"
#include "tools/meshes.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------ Fixture ----------------------------- */
class BuildTest: public ::testing::Test {
    protected:
        tests::tools::TempDir _root;
        xmesh::project::Settings _settings;
        std::vector<std::string> _ran;

        void SetUp(void) override
        {
            this->_settings.gpu = false;
            this->_settings.colmap = (this->_root / "no-colmap").string(); // never run
        };

        // What each step leaves behind
        static void write_(const std::filesystem::path& output)
        {
            if (output.filename() == "images.txt") {
                tests::tools::put(output.parent_path() / "cameras.txt", "1 PINHOLE 100 100 50 50 50 50\n");
                tests::tools::put(output, "1 1 0 0 0 0 0 0 1 a.jpg\n\n2 1 0 0 0 -1 0 0 1 b.jpg\n\n3 1 0 0 0 0 0 -1 1 c.jpg\n\n");
            } else if (output.extension() == ".ply") {
                tests::tools::put(output, xmesh::io::write_ply(tests::tools::cube()));
            } else if (output.has_extension()) {
                tests::tools::put(output, "made");
            } else if (!output.empty()) {
                std::filesystem::create_directories(output);
            }
        };

        xmesh::project::Project create_(const std::vector<std::string>& photos)
        {
            xmesh::project::Project project = xmesh::project::create_project(this->_root.path(), "cup", xmesh::capture::Mode::Object);

            for (const std::string& photo: photos)
                tests::tools::put(project.capture().images() / photo, photo);
            return project;
        };

        x::app::JobStatus build_(xmesh::project::Project& project)
        {
            const xmesh::recon::Runner runner = [this](const xmesh::recon::Step& step, const std::stop_token&, const xmesh::recon::Output&) {
                this->_ran.push_back(step.name);
                BuildTest::write_(step.output);
                return 0;
            };
            x::app::Job job("build", [&](x::app::JobControl& control) {
                (void)xmesh::project::build_model(project, this->_settings, control, [](std::string_view) { /* Nothing */ }, runner);
            });

            job.run();
            return job.status();
        };

        // The trainer leaves one splat
        x::app::JobStatus train_(xmesh::project::Project& project)
        {
            const xmesh::recon::Runner runner = [this](const xmesh::recon::Step& step, const std::stop_token&, const xmesh::recon::Output&) {
                xmesh::io::Splat splat;

                splat.opacity = 0.9;
                this->_ran.push_back(step.name);
                tests::tools::put(step.output, xmesh::io::write_splat_ply({splat}));
                return 0;
            };
            x::app::Job job("splats", [&](x::app::JobControl& control) {
                (void)xmesh::project::build_splats(project, this->_settings, control, [](std::string_view) { /* Nothing */ }, runner);
            });

            job.run();
            return job.status();
        };
};

/* ---------------------------- build_model --------------------------- */
TEST_F(BuildTest, PosesThenSurface) {
    xmesh::project::Project project = this->create_({"a.jpg", "b.jpg", "c.jpg"});
    const x::app::JobStatus status = this->build_(project);

    ASSERT_EQ(status.state, x::app::JobState::Done) << status.error;
    ASSERT_FALSE(this->_ran.empty());
    EXPECT_EQ(this->_ran.front(), "colmap-features");
    EXPECT_EQ(this->_ran.back(), "openmvs-texture");
    EXPECT_TRUE(project.hasModel());
    EXPECT_EQ(project.loadModel().triangles.size(), 12u);
}

TEST_F(BuildTest, ThreePhotosAtLeast) {
    xmesh::project::Project project = this->create_({"a.jpg", "b.jpg"});

    EXPECT_EQ(this->build_(project).state, x::app::JobState::Failed);
    EXPECT_TRUE(this->_ran.empty());
}

TEST_F(BuildTest, TheScaleSurvivesASecondBuild) {
    xmesh::project::Project project = this->create_({"a.jpg", "b.jpg", "c.jpg"});

    (void)this->build_(project);
    (void)project.rescale(std::vector<xmesh::scale::Segment>{{{0, 0, 0}, {1, 0, 0}, 0.5}}, xmesh::scale::Source::Distance);
    (void)this->build_(project);
    EXPECT_EQ(project.estimate().source, xmesh::scale::Source::Distance);
}

TEST_F(BuildTest, MarkerSideIsAboveZero) {
    xmesh::project::Project project = this->create_({});

    EXPECT_EQ(tests::tools::code_of([&] {xmesh::project::set_marker(project, 0);}), utils::exception::InternalCode::InvalidArgument);
}

/* --------------------------- build_splats --------------------------- */
TEST_F(BuildTest, SplatsNeedABuiltModel) {
    xmesh::project::Project project = this->create_({"a.jpg", "b.jpg", "c.jpg"});

    EXPECT_EQ(this->train_(project).state, x::app::JobState::Failed);
    EXPECT_TRUE(this->_ran.empty());
}

TEST_F(BuildTest, SplatsFromTheCamerasOfTheModel) {
    xmesh::project::Project project = this->create_({"a.jpg", "b.jpg", "c.jpg"});

    (void)this->build_(project);
    std::filesystem::create_directories(project.workspace().dense() / "images"); // what the undistortion leaves
    this->_ran.clear();

    const x::app::JobStatus status = this->train_(project);

    ASSERT_EQ(status.state, x::app::JobState::Done) << status.error;
    EXPECT_EQ(this->_ran, (std::vector<std::string>{"brush-train"}));
    EXPECT_TRUE(project.hasSplats());
    EXPECT_EQ(project.loadSplats().size(), 1u);
}
