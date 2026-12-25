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
##  @file parse.cpp

File Description:
##  Unit tests of the lengths, points & measures of the command line
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/app/parse.hpp"
#include "tools/errors.hpp"
#include <gtest/gtest.h>
#include <vector>

/* ------------------------------- parse ------------------------------ */
TEST(Parse, LengthsAreInMillimetresByDefault) {
    EXPECT_DOUBLE_EQ(xmesh::app::parse_length("25"), 0.025);
    EXPECT_DOUBLE_EQ(xmesh::app::parse_length("25mm"), 0.025);
    EXPECT_DOUBLE_EQ(xmesh::app::parse_length("2.5cm"), 0.025);
    EXPECT_DOUBLE_EQ(xmesh::app::parse_length("1.5m"), 1.5);
}

TEST(Parse, Segments) {
    const std::vector<xmesh::scale::Segment> segments = xmesh::app::parse_segments("0,0,0:1,0,0:10cm;0,0,0:0,-2,0:5");

    ASSERT_EQ(segments.size(), 2u);
    EXPECT_DOUBLE_EQ(segments[0].length, 0.1);
    EXPECT_EQ(segments[1].b, (xmesh::geometry::Vec3{0, -2, 0}));
    EXPECT_EQ(xmesh::app::parse_points("1,2,3;4,5,6").size(), 2u);
}

TEST(Parse, Refusals) {
    for (const char* text: {"", "-3", "0", "3 km", "nan", "inf"})
        EXPECT_EQ(tests::tools::code_of([text] {(void)xmesh::app::parse_length(text);}), utils::exception::InternalCode::InvalidArgument) << text;
    for (const char* text: {"1,2", "1,2,3,4", "a,b,c", ""})
        EXPECT_EQ(tests::tools::code_of([text] {(void)xmesh::app::parse_point(text);}), utils::exception::InternalCode::InvalidArgument) << text;
    for (const char* text: {"0,0,0:1,0,0", ""})
        EXPECT_EQ(tests::tools::code_of([text] {(void)xmesh::app::parse_segments(text);}), utils::exception::InternalCode::InvalidArgument) << text;
    EXPECT_EQ(tests::tools::code_of([] {(void)xmesh::app::parse_points("");}), utils::exception::InternalCode::InvalidArgument);
}
