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
##  @file compare.cpp

File Description:
##  Unit tests of the comparison of two projects
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/project/compare.hpp"
#include "xmesh/core/project/summary.hpp"
#include "tools/TempDir.hpp"
#include "tools/errors.hpp"
#include "tools/meshes.hpp"
#include <gtest/gtest.h>
#include <memory>
#include <vector>
#include <string>

/* ------------------------------ Fixture ----------------------------- */
class CompareTest: public ::testing::Test {
    protected:
        tests::tools::TempDir _root;
        xmesh::mesh::Mesh _first = tests::tools::grid(20, 1.0, tests::tools::relief);
        std::vector<xmesh::geometry::Vec3> _places = {_first.positions.front(), _first.positions[20], _first.positions.back()};

        xmesh::project::Project built_(const std::string& name, const xmesh::mesh::Mesh& mesh)
        {
            const xmesh::project::Project project = xmesh::project::create_project(this->_root.path(), name, xmesh::capture::Mode::Object);

            project.saveModel(mesh);
            return xmesh::project::open_project(this->_root.path(), name);
        };

        // A built project whose scale was given by a measure: the shown model is `factor` times the mesh
        xmesh::project::Project scaled_(const std::string& name, const xmesh::mesh::Mesh& mesh, const double factor)
        {
            xmesh::project::Project project = this->built_(name, mesh);

            (void)project.rescale(std::vector<xmesh::scale::Segment>{{{0, 0, 0}, {1, 0, 0}, factor}}, xmesh::scale::Source::Distance);
            return project;
        };

        // The first scan with something on it
        xmesh::mesh::Mesh more_(void) const
        {
            xmesh::mesh::Mesh mesh = this->_first;
            xmesh::mesh::Mesh added = tests::tools::grid(2, 0.2);

            xmesh::mesh::transform(added, {1.0, {}, {0, 0.6, 0}});
            xmesh::mesh::append(mesh, added);
            return mesh;
        };
};

/* ------------------------------ Compare ----------------------------- */
TEST_F(CompareTest, WhatAppearedIsFoundAndNoModelChanges) {
    const xmesh::project::Project project = this->built_("first", this->_first);
    const xmesh::project::Project other = this->built_("second", this->more_());
    const xmesh::project::Comparison result = xmesh::project::compare(project, other, 0.01, this->_places, this->_places);

    EXPECT_EQ(result.other, "second");
    EXPECT_DOUBLE_EQ(result.tolerance, 0.01);
    EXPECT_GT(result.changed.largest, 0.2);
    EXPECT_LT(result.changed.within, 1.0);
    EXPECT_GT(result.missing.within, 0.99);
    EXPECT_TRUE(std::filesystem::exists(result.changedFile));
    EXPECT_TRUE(std::filesystem::exists(result.missingFile));
    EXPECT_TRUE(std::filesystem::exists(project.compareFolder() / "second.json"));
    EXPECT_FALSE(project.edited());
    EXPECT_EQ(xmesh::project::comparison_json(result).at("other"), "second");
    EXPECT_EQ(xmesh::project::comparison_lines(result).size(), 4u);
}

TEST_F(CompareTest, TheSizeDifferenceOfTwoScaledScansIsTold) {
    const xmesh::project::Project project = this->scaled_("first", this->_first, 1.0);
    const xmesh::project::Project same = this->scaled_("same", this->_first, 1.0);
    const xmesh::project::Project larger = this->scaled_("larger", this->_first, 1.03);
    const xmesh::project::Comparison quiet = xmesh::project::compare(project, same);
    const xmesh::project::Comparison told = xmesh::project::compare(project, larger);

    ASSERT_TRUE(quiet.sizeDifference.has_value());
    EXPECT_NEAR(*quiet.sizeDifference, 0.0, 1e-3);
    EXPECT_EQ(xmesh::project::size_difference_text(*quiet.sizeDifference).find("over"), std::string::npos);
    ASSERT_TRUE(told.sizeDifference.has_value());
    EXPECT_NEAR(*told.sizeDifference, 0.03, 5e-3);
    EXPECT_NE(xmesh::project::size_difference_text(*told.sizeDifference).find("over 1 % (other scan larger)"), std::string::npos);
    EXPECT_EQ(xmesh::project::comparison_lines(told).size(), 5u);
    // Neither scan is resized
    EXPECT_NEAR(larger.estimate().factor, 1.03, 1e-9);
}

TEST_F(CompareTest, TheWarningsOfAScaleStayWithTheProject) {
    xmesh::project::Project project = this->built_("first", this->_first);

    (void)project.rescale(std::vector<xmesh::scale::Segment>{{{0, 0, 0}, {1, 0, 0}, 1.0}, {{0, 0, 0}, {0, 0, 1}, 1.1}},
        xmesh::scale::Source::Distance);

    const xmesh::project::Project opened = xmesh::project::open_project(this->_root.path(), "first");

    ASSERT_EQ(opened.estimate().warnings.size(), 1u);
    EXPECT_NE(xmesh::project::summary_text(xmesh::project::summarize(opened, false)).find("warning: the measures disagree"),
        std::string::npos);
}

TEST_F(CompareTest, Refusals) {
    const xmesh::project::Project project = this->built_("first", this->_first);
    const xmesh::project::Project other = this->built_("second", this->_first);
    const xmesh::project::Project empty = xmesh::project::create_project(this->_root.path(), "empty", xmesh::capture::Mode::Object);

    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::project::compare(project, project);}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::project::compare(project, other, 0.0);}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(tests::tools::code_of([&] {(void)xmesh::project::compare(project, empty);}), utils::exception::InternalCode::Read);
}

TEST_F(CompareTest, TheJobGivesItsResult) {
    const xmesh::project::Project project = this->built_("first", this->_first);
    const xmesh::project::Project other = this->built_("second", this->more_());
    const std::shared_ptr<xmesh::project::Comparison> result = std::make_shared<xmesh::project::Comparison>();
    const std::unique_ptr<x::app::Job> job = xmesh::project::make_compare_job(project.folder(), other.folder(), std::nullopt, {}, result);

    job->start();
    EXPECT_EQ(job->wait(), x::app::JobState::Done);
    EXPECT_EQ(result->other, "second");
    EXPECT_GT(result->tolerance, 0.0);
}
