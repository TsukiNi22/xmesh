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
##  @file plan.cpp

File Description:
##  Unit tests of the SVG and PDF of a floor plan
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/export/plan.hpp"
#include "tools/TempDir.hpp"
#include "tools/errors.hpp"
#include "tools/room.hpp"
#include <gtest/gtest.h>
#include <string>

/* ---------------------------- WritePlan ----------------------------- */
TEST(Plan, ASvgAtARoundScale) {
    const std::string svg = xmesh::io::write_plan_svg(xmesh::mesh::floor_plan(tests::tools::room()));

    EXPECT_TRUE(svg.starts_with("<svg "));
    EXPECT_TRUE(svg.ends_with("</svg>\n"));
    EXPECT_NE(svg.find("<polyline"), std::string::npos);
    EXPECT_NE(svg.find("1:50,"), std::string::npos);
}

TEST(Plan, APlanWithoutScaleSaysSo) {
    xmesh::mesh::Mesh mesh = tests::tools::room();

    mesh.scaled = false;
    EXPECT_NE(xmesh::io::write_plan_svg(xmesh::mesh::floor_plan(mesh)).find("no real scale"), std::string::npos);
}

TEST(Plan, ThePdfPointsAtItsOwnTable) {
    const std::string pdf = xmesh::io::write_plan_pdf(xmesh::mesh::floor_plan(tests::tools::room()));
    const std::size_t mark = pdf.rfind("startxref\n");

    EXPECT_TRUE(pdf.starts_with("%PDF-1.4\n"));
    EXPECT_TRUE(pdf.ends_with("%%EOF\n"));
    ASSERT_NE(mark, std::string::npos);
    EXPECT_EQ(std::stoul(pdf.substr(mark + 10)), pdf.find("xref\n"));
}

/* ------------------------------ SavePlan ---------------------------- */
TEST(Plan, AFileIsReplacedOnlyWhenAsked) {
    const tests::tools::TempDir root;
    const xmesh::mesh::FloorPlan plan = xmesh::mesh::floor_plan(tests::tools::room());

    xmesh::io::save_plan(plan, root / "plan.svg");
    EXPECT_TRUE(std::filesystem::exists(root / "plan.svg"));
    EXPECT_EQ(tests::tools::code_of([&] {xmesh::io::save_plan(plan, root / "plan.svg");}), utils::exception::InternalCode::InvalidArgument);
    xmesh::io::save_plan(plan, root / "plan.svg", true);
    xmesh::io::save_plan(plan, root / "PLAN.PDF");
    EXPECT_TRUE(std::filesystem::exists(root / "PLAN.PDF"));
    EXPECT_EQ(tests::tools::code_of([&] {xmesh::io::save_plan(plan, root / "plan.txt");}), utils::exception::InternalCode::InvalidArgument);
}
