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
##  @file edit.cpp

File Description:
##  Unit tests of the cleanup & of the merge of the models of projects
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/project/edit.hpp"
#include "tools/TempDir.hpp"
#include "tools/errors.hpp"
#include "tools/meshes.hpp"
#include <gtest/gtest.h>
#include <vector>

/* ------------------------------ Fixture ----------------------------- */
class EditTest: public ::testing::Test {
    protected:
        tests::tools::TempDir _root;

        xmesh::project::Project built_(const std::string& name, const xmesh::mesh::Mesh& mesh)
        {
            const xmesh::project::Project project = xmesh::project::create_project(this->_root.path(), name, xmesh::capture::Mode::Object);

            project.saveModel(mesh);
            return xmesh::project::open_project(this->_root.path(), name);
        };
};

/* --------------------------- CleanRequest --------------------------- */
TEST(CleanRequest, StepsAsked) {
    const xmesh::project::CleanRequest request = xmesh::project::clean_request(
        x::app::Value::parse(R"({"floor": true, "holes": false, "faces": 500, "crop": {"low": [0, 0, 0], "high": [1, 2, 3]}})"));

    EXPECT_TRUE(request.floor);
    EXPECT_FALSE(request.holes);
    EXPECT_EQ(request.faces, 500u);
    ASSERT_TRUE(request.crop.has_value());
    EXPECT_DOUBLE_EQ(request.crop->high.z, 3.0);
    EXPECT_FALSE(request.empty());
    EXPECT_TRUE(xmesh::project::clean_request(x::app::Value::object()).empty());
}

TEST(CleanRequest, Refusals) {
    for (const char* text: {"[]", R"({"paint": true})", R"({"floor": 1})", R"({"faces": -1})", R"({"crop": {"low": [0, 0, 0]}})",
        R"({"crop": true})"})
        EXPECT_EQ(tests::tools::code_of([text] {(void)xmesh::project::clean_request(x::app::Value::parse(text));}),
            utils::exception::InternalCode::InvalidArgument) << text;
}

/* ------------------------------- Clean ------------------------------ */
TEST_F(EditTest, TheCleanedModelIsKeptBesideTheFirstOne) {
    xmesh::mesh::Mesh mesh = tests::tools::cube();

    mesh.triangles.erase(mesh.triangles.begin(), mesh.triangles.begin() + 2);

    const xmesh::project::Project project = this->built_("cup", mesh);
    xmesh::project::CleanRequest request;

    request.holes = true;

    const xmesh::project::CleanReport report = xmesh::project::clean(project, request);

    EXPECT_EQ(report.before, 10u);
    EXPECT_EQ(report.after, 14u);
    EXPECT_TRUE(report.health.watertight());
    EXPECT_TRUE(project.edited());
    EXPECT_EQ(project.loadModel().triangles.size(), 14u);
    project.revert();
    EXPECT_FALSE(project.edited());
    EXPECT_EQ(project.loadModel().triangles.size(), 10u);
}

TEST_F(EditTest, NothingIsSavedWhenNothingWouldBeLeft) {
    const xmesh::project::Project project = this->built_("cup", tests::tools::cube());
    xmesh::project::CleanRequest request;

    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::project::clean(project, request);}), utils::exception::InternalCode::InvalidArgument);
    request.crop = xmesh::mesh::Bounds{{10, 10, 10}, {11, 11, 11}};
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::project::clean(project, request);}), utils::exception::InternalCode::InvalidAction);
    EXPECT_FALSE(project.edited());
}

/* ------------------------------- Merge ------------------------------ */
TEST_F(EditTest, AMergeAddsWhatTheOtherPassSaw) {
    const xmesh::mesh::Mesh first = tests::tools::grid(20, 1.0, tests::tools::relief);
    xmesh::mesh::Mesh second = first;
    xmesh::mesh::Mesh more = tests::tools::grid(2, 0.2);

    xmesh::mesh::transform(more, {1.0, {}, {0, 0.6, 0}});
    xmesh::mesh::append(second, more);

    const xmesh::project::Project project = this->built_("first", first);
    const xmesh::project::Project other = this->built_("second", second);
    const std::vector<xmesh::geometry::Vec3> places = {first.positions.front(), first.positions[20], first.positions.back()};
    const xmesh::project::MergeReport report = xmesh::project::merge(project, other, places, places);

    EXPECT_EQ(report.added, 8u);
    EXPECT_EQ(project.loadModel().triangles.size(), 808u);
}

TEST_F(EditTest, MergeRefusals) {
    const xmesh::project::Project project = this->built_("cup", tests::tools::cube());
    const xmesh::project::Project other = this->built_("other", tests::tools::cube());
    const std::vector<xmesh::geometry::Vec3> two = {{0, 0, 0}, {1, 0, 0}};

    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::project::merge(project, project);}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::project::merge(project, other, two, two);}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_FALSE(project.edited());
}
