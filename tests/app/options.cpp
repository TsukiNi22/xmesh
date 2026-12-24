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
##  @file options.cpp

File Description:
##  Unit tests of the command line: commands, targets & flags
\**************************************************************/

#define _Exception
#define _Arguments
#include <utils/utils.hpp>
#include "xmesh/app/options.hpp"
#include "tools/errors.hpp"
#include <initializer_list>
#include <gtest/gtest.h>
#include <string>
#include <vector>

static xmesh::app::Options read(const std::initializer_list<const char*> arguments)
{
    std::vector<const char*> argv = {"xmesh"};
    utils::arguments::ArgParser parser;

    argv.insert(argv.end(), arguments.begin(), arguments.end());
    xmesh::app::declare_options(parser);
    return xmesh::app::read_options(parser, static_cast<int>(argv.size()), argv.data());
}

/* ------------------------------ options ----------------------------- */
TEST(Options, CommandAndTargets) {
    const xmesh::app::Options options = read({"import", "cup", "photos", "walk.mp4"});

    EXPECT_EQ(options.command, "import");
    EXPECT_EQ(options.targets, (std::vector<std::string>{"cup", "photos", "walk.mp4"}));
    EXPECT_TRUE(read({}).command.empty());
}

TEST(Options, TheValueOfAFlagIsNeverATarget) {
    const xmesh::app::Options options = read({"build", "--quality", "high", "cup", "--no-gpu", "--marker", "50"});

    EXPECT_EQ(options.targets, (std::vector<std::string>{"cup"}));
    EXPECT_EQ(options.quality, "high");
    EXPECT_TRUE(options.noGpu);
    ASSERT_TRUE(options.marker.has_value());
    EXPECT_DOUBLE_EQ(*options.marker, 50.0);
}

TEST(Options, ANewDeviceNeedsAYesByDefault) {
    EXPECT_TRUE(read({"serve"}).confirm);
    EXPECT_TRUE(read({"serve", "--confirm"}).confirm);
    EXPECT_FALSE(read({"serve", "--no-confirm"}).confirm);
}

TEST(Options, Refusals) {
    EXPECT_EQ(tests::tools::code_of([] {(void)read({"fly"});}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(tests::tools::code_of([] {(void)read({"view", "--port", "70000"});}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_TRUE(tests::tools::code_of([] {(void)read({"capture", "cup", "--interval", "0"});}).has_value());
    EXPECT_TRUE(tests::tools::code_of([] {(void)read({"list", "--nothing"});}).has_value());
}

TEST(Options, TheStepsOfACleanup) {
    const xmesh::app::Options options = read({"clean", "cup", "--floor", "--holes", "--faces", "5000", "--crop", "0,0,0:1,1,1"});

    EXPECT_EQ(options.targets, (std::vector<std::string>{"cup"}));
    EXPECT_TRUE(options.floor);
    EXPECT_TRUE(options.holes);
    EXPECT_FALSE(options.solid);
    EXPECT_FALSE(options.reset);
    EXPECT_EQ(options.faces, 5000u);
    EXPECT_EQ(options.crop, "0,0,0:1,1,1");
    EXPECT_EQ(read({"merge", "cup", "cup2"}).command, "merge");
    EXPECT_EQ(read({"masks", "cup", "--background", "empty.jpg"}).background, "empty.jpg");
}

TEST(Options, ThePointsOfAMeasure) {
    const xmesh::app::Options options = read({"measure", "room", "--points", "0,0,0;1,0,0;1,0,1", "--height", "0,2,0"});

    EXPECT_EQ(options.command, "measure");
    EXPECT_EQ(options.points, "0,0,0;1,0,0;1,0,1");
    EXPECT_EQ(options.height, "0,2,0");
}

TEST(Options, Splats) {
    EXPECT_EQ(read({"splat", "cup"}).command, "splat");
    EXPECT_TRUE(read({"export", "cup", "--splats"}).splats);
    EXPECT_FALSE(read({"export", "cup"}).splats);
}

TEST(Options, FloorPlanAndComparison) {
    const xmesh::app::Options plan = read({"plan", "room", "room.pdf", "--cut", "1.1m"});
    const xmesh::app::Options compare = read({"compare", "room", "later", "--tolerance", "20mm"});

    EXPECT_EQ(plan.command, "plan");
    EXPECT_EQ(plan.targets, (std::vector<std::string>{"room", "room.pdf"}));
    EXPECT_EQ(plan.cut, "1.1m");
    EXPECT_EQ(compare.command, "compare");
    EXPECT_EQ(compare.targets, (std::vector<std::string>{"room", "later"}));
    EXPECT_EQ(compare.tolerance, "20mm");
}
