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
##  @file Project.cpp

File Description:
##  Unit tests of the projects, their settings & their summary
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/project/settings.hpp"
#include "xmesh/core/project/summary.hpp"
#include "xmesh/core/project/Project.hpp"
#include "tools/TempDir.hpp"
#include "tools/errors.hpp"
#include "tools/meshes.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------ Fixture ----------------------------- */
class ProjectTest: public ::testing::Test {
    protected:
        tests::tools::TempDir _root;

        xmesh::project::Project create_(const std::string& name = "cup") {return xmesh::project::create_project(this->_root.path(), name, xmesh::capture::Mode::Object);};
};

/* ------------------------------ Project ----------------------------- */
TEST_F(ProjectTest, Names) {
    EXPECT_TRUE(xmesh::project::valid_name("cup-2_b.v1"));
    for (const char* name: {"", ".hidden", "a/b", "a b", ".."})
        EXPECT_FALSE(xmesh::project::valid_name(name)) << name;
    EXPECT_FALSE(xmesh::project::valid_name(std::string(65, 'a')));
}

TEST_F(ProjectTest, CreateOpenListRemove) {
    (void)this->create_("b");
    (void)this->create_("a");
    EXPECT_EQ(xmesh::project::list_projects(this->_root.path()), (std::vector<std::string>{"a", "b"}));
    EXPECT_EQ(xmesh::project::open_project(this->_root.path(), "a").capture().mode, xmesh::capture::Mode::Object);
    EXPECT_EQ(xmesh::project::open_project(this->_root.path(), (this->_root / "b").string()).name(), "b");
    xmesh::project::remove_project(this->_root.path(), "a");
    EXPECT_EQ(xmesh::project::list_projects(this->_root.path()), (std::vector<std::string>{"b"}));
}

TEST_F(ProjectTest, Refusals) {
    (void)this->create_();
    EXPECT_EQ(tests::tools::code_of([&] {(void)this->create_();}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(tests::tools::code_of([&] {(void)this->create_("../out");}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::project::open_project(this->_root.path(), "none");}), utils::exception::InternalCode::Read);
    EXPECT_EQ(tests::tools::code_of([&] {xmesh::project::remove_project(this->_root.path(), "..");}), utils::exception::InternalCode::Read);
    EXPECT_TRUE(std::filesystem::exists(this->_root / "cup"));
}

TEST_F(ProjectTest, ModelIsShownScaled) {
    xmesh::project::Project project = this->create_();

    EXPECT_FALSE(project.hasModel());
    EXPECT_EQ(tests::tools::code_of([&] {(void)project.loadModel();}), utils::exception::InternalCode::Read);
    project.saveModel(tests::tools::cube(2.0));
    EXPECT_FALSE(project.loadModel().scaled);

    // The side of 2 units of the model measures 10 cm
    const std::vector<xmesh::scale::Segment> measure = {{{-1, -1, -1}, {1, -1, -1}, 0.1}};
    const xmesh::scale::Estimate estimate = project.rescale(measure, xmesh::scale::Source::Distance);
    const xmesh::mesh::Mesh scaled = project.loadModel();

    EXPECT_DOUBLE_EQ(estimate.factor, 0.05);
    EXPECT_TRUE(scaled.scaled);
    EXPECT_NEAR(xmesh::mesh::bounds(scaled).size().x, 0.1, 1e-6);
}

TEST_F(ProjectTest, ASecondMeasureComesOnTopOfTheFirst) {
    xmesh::project::Project project = this->create_();
    const std::vector<xmesh::scale::Segment> first = {{{0, 0, 0}, {1, 0, 0}, 2.0}};
    const std::vector<xmesh::scale::Segment> second = {{{0, 0, 0}, {1, 0, 0}, 3.0}};

    project.saveModel(tests::tools::cube());
    (void)project.rescale(first, xmesh::scale::Source::Distance);
    EXPECT_DOUBLE_EQ(project.rescale(second, xmesh::scale::Source::Distance).factor, 6.0);
    EXPECT_DOUBLE_EQ(xmesh::project::open_project(this->_root.path(), "cup").estimate().factor, 6.0);
    EXPECT_EQ(tests::tools::code_of([&] {(void)project.rescale({}, xmesh::scale::Source::Distance);}), utils::exception::InternalCode::InvalidArgument);
}

/* ------------------------------ Summary ----------------------------- */
TEST_F(ProjectTest, Summary) {
    xmesh::project::Project project = this->create_();

    EXPECT_NE(xmesh::project::summary_text(xmesh::project::summarize(project, true)).find("scale: unscaled\n"), std::string::npos);
    EXPECT_FALSE(xmesh::project::summary_json(xmesh::project::summarize(project, true)).contains("model"));
    project.saveModel(tests::tools::cube(2.0));
    EXPECT_EQ(xmesh::project::size_text(xmesh::project::summarize(project, true)), "unscaled");
    (void)project.rescale(std::vector<xmesh::scale::Segment>{{{0, 0, 0}, {2, 0, 0}, 0.1}}, xmesh::scale::Source::Distance);

    const xmesh::project::Summary summary = xmesh::project::summarize(project, true);

    EXPECT_EQ(summary.triangles, 12u);
    EXPECT_EQ(xmesh::project::size_text(summary), "10.0 x 10.0 x 10.0 cm");
    EXPECT_NE(xmesh::project::summary_text(summary).find("scale: distance (1 measure)\n"), std::string::npos);
    EXPECT_EQ(xmesh::project::summary_json(summary)["scale"]["source"], "distance");
}

TEST_F(ProjectTest, FreeName) {
    EXPECT_EQ(xmesh::project::free_name(this->_root.path(), "cup"), "cup");
    (void)this->create_();
    EXPECT_EQ(xmesh::project::free_name(this->_root.path(), "cup"), "cup-2");
    (void)this->create_("cup-2");
    EXPECT_EQ(xmesh::project::free_name(this->_root.path(), "cup"), "cup-3");
    EXPECT_EQ(xmesh::project::free_name(this->_root.path(), "../up"), "scan");
}

TEST_F(ProjectTest, ImportedFromACaptureFile) {
    xmesh::capture::Capture capture;

    capture.folder = this->_root / "source";
    capture.mode = xmesh::capture::Mode::Object;
    capture.name = "cup";
    xmesh::capture::save_capture(capture);
    tests::tools::put(capture.images() / "a.jpg", "a");
    xmesh::capture::pack_capture(capture, this->_root / "cup.xcap");

    const xmesh::project::Project project = xmesh::project::import_project(this->_root.path(), "cup", this->_root / "cup.xcap");

    EXPECT_EQ(project.name(), "cup");
    EXPECT_EQ(xmesh::capture::list_images(project.capture()).size(), 1U);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::project::import_project(this->_root.path(), "cup", this->_root / "cup.xcap");}),
        utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::project::import_project(this->_root.path(), "../up", this->_root / "cup.xcap");}),
        utils::exception::InternalCode::InvalidArgument);
}

TEST_F(ProjectTest, DamagedCaptureLeavesNoProject) {
    tests::tools::put(this->_root / "bad.xcap", "not a zip");
    EXPECT_NE(tests::tools::code_of([&] {(void)xmesh::project::import_project(this->_root.path(), "bad", this->_root / "bad.xcap");}),
        std::nullopt);
    EXPECT_FALSE(std::filesystem::exists(this->_root / "bad"));
}

/* ------------------------------ Settings ---------------------------- */
TEST(Settings, SavedThenLoaded) {
    const tests::tools::TempDir folder;
    xmesh::project::Settings settings;

    settings.engine = "colmap-dense";
    settings.gpu = false;
    settings.linkPort = 5000;
    xmesh::project::save_settings(settings, folder / "settings.toml");

    const xmesh::project::Settings read = xmesh::project::load_settings(folder / "settings.toml");

    EXPECT_EQ(read.engine, "colmap-dense");
    EXPECT_FALSE(read.gpu);
    EXPECT_EQ(read.linkPort, 5000);
}

TEST(Settings, MissingFileAndKeysKeepTheDefaults) {
    const tests::tools::TempDir folder;

    EXPECT_EQ(xmesh::project::load_settings(folder / "none.toml").engine, "openmvs");
    tests::tools::put(folder / "settings.toml", "[rebuild]\nquality = \"high\"\n");
    EXPECT_EQ(xmesh::project::load_settings(folder / "settings.toml").quality, "high");
    EXPECT_EQ(xmesh::project::load_settings(folder / "settings.toml").engine, "openmvs");
    tests::tools::put(folder / "settings.toml", "[rebuild\n");
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::project::load_settings(folder / "settings.toml");}), utils::exception::InternalCode::Parser);
}
