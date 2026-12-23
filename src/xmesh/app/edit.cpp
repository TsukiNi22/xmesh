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
##  The words of the command line turned into the requests of the core
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/project/compare.hpp"
#include "xmesh/core/mesh/floorplan.hpp"
#include "xmesh/core/capture/masks.hpp"
#include "xmesh/core/project/edit.hpp"
#include "xmesh/core/export/plan.hpp"
#include "xmesh/app/parse.hpp"
#include "xmesh/app/edit.hpp"
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

static xmesh::project::Project opened(const xmesh::app::Options& options, const xmesh::project::Context& context,
    const std::size_t index, const std::string& usage)
{
    if (options.targets.size() <= index)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "usage: xmesh " + usage);
    return xmesh::project::open_project(context.root(), options.targets[index]);
}

static void show_progress(const std::size_t done, const std::size_t total, const std::string_view step)
{
    std::cerr << "[" << done + 1 << "/" << total << "] " << step << std::endl;
}

_nodiscard int xmesh::app::command_masks(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const xmesh::project::Project project = opened(options, context, 0, "masks <name> [--background photo] [--force]");

    if (!options.background.empty()) xmesh::capture::set_background(project.capture(), options.background);

    // A new background changes every mask
    const bool replace = options.force || !options.background.empty();
    const std::size_t written = xmesh::capture::make_masks(project.capture(), replace, [](const std::size_t done, const std::size_t total) {
        std::cerr << "\rmask " << done << "/" << total << (done == total ? "\n" : "") << std::flush;
    });

    std::cout << written << " masks written in " << project.capture().masks().string() << std::endl;
    if (written == 0) std::cout << "every photo already has one (--force computes them again)" << std::endl;
    return OK;
}

_nodiscard int xmesh::app::command_clean(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const std::string usage = "clean <name> [--crop box] [--floor] [--pieces] [--holes] [--smooth] [--solid] [--faces n] | --reset";
    const xmesh::project::Project project = opened(options, context, 0, usage);
    xmesh::project::CleanRequest request;

    if (!options.crop.empty()) {
        const std::size_t cut = options.crop.find(':');

        if (cut == std::string::npos)
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "a box is x,y,z:x,y,z, not " + options.crop);

        const xmesh::geometry::Vec3 first = xmesh::app::parse_point(options.crop.substr(0, cut));
        const xmesh::geometry::Vec3 second = xmesh::app::parse_point(options.crop.substr(cut + 1));

        request.crop = xmesh::mesh::Bounds{{std::min(first.x, second.x), std::min(first.y, second.y), std::min(first.z, second.z)},
            {std::max(first.x, second.x), std::max(first.y, second.y), std::max(first.z, second.z)}};
    }
    request.floor = options.floor;
    request.pieces = options.pieces;
    request.holes = options.holes;
    request.smooth = options.smooth;
    request.solid = options.solid;
    request.faces = options.faces;

    if (options.reset) {
        if (!request.empty())
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "--reset goes alone: " + usage);
        std::cout << (project.edited() ? "back to the model of the build" : "nothing to undo") << std::endl;
        project.revert();
        return OK;
    }
    // No step asked: the two which never remove anything wanted
    if (request.empty()) {
        request.pieces = true;
        request.holes = true;
    }

    const xmesh::project::CleanReport report = xmesh::project::clean(project, request, show_progress);

    for (const std::string& note: report.notes)
        std::cout << note << std::endl;
    std::cout << report.before << " -> " << report.after << " triangles, "
        << (report.health.watertight() ? "closed" : "open") << " (" << report.health.boundary << " open edges, "
        << report.health.pieces << " pieces)" << std::endl;
    return OK;
}

_nodiscard int xmesh::app::command_merge(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const std::string usage = "merge <name> <other> [--points 'x,y,z;...' --onto 'x,y,z;...']";
    const xmesh::project::Project project = opened(options, context, 0, usage);
    const xmesh::project::Project other = opened(options, context, 1, usage);
    std::vector<xmesh::geometry::Vec3> points;
    std::vector<xmesh::geometry::Vec3> onto;

    if (!options.points.empty()) points = xmesh::app::parse_points(options.points);
    if (!options.onto.empty()) onto = xmesh::app::parse_points(options.onto);

    const xmesh::project::MergeReport report = xmesh::project::merge(project, other, points, onto);

    std::cout << report.added << " triangles added from " << other.name() << " (gap " << report.rms << ", "
        << static_cast<int>(report.overlap * 100.0) << "% seen by both)" << std::endl;
    std::cout << "xmesh clean " << project.name() << " --reset undoes it" << std::endl;
    return OK;
}

_nodiscard int xmesh::app::command_plan(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const std::string usage = "plan <name> <file.svg|.pdf> [--cut 1.2m] [--force]";
    const xmesh::project::Project project = opened(options, context, 0, usage);
    std::optional<double> cut;

    if (options.targets.size() < 2)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "usage: xmesh " + usage);
    if (!options.cut.empty()) cut = xmesh::app::parse_length(options.cut);

    const xmesh::mesh::FloorPlan plan = xmesh::mesh::floor_plan(project.loadModel(), cut);

    xmesh::io::save_plan(plan, options.targets[1], options.force);
    if (!plan.scaled) std::cerr << "warning: the model is unscaled, the plan has no dimensions (see xmesh scale)" << std::endl;
    std::cout << options.targets[1] << std::endl;
    return OK;
}

_nodiscard int xmesh::app::command_compare(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const std::string usage = "compare <name> <other> [--tolerance 10mm] [--points 'x,y,z;...' --onto 'x,y,z;...'] [--json]";
    const xmesh::project::Project project = opened(options, context, 0, usage);
    const xmesh::project::Project other = opened(options, context, 1, usage);
    std::vector<xmesh::geometry::Vec3> points;
    std::vector<xmesh::geometry::Vec3> onto;
    std::optional<double> tolerance;

    if (!options.points.empty()) points = xmesh::app::parse_points(options.points);
    if (!options.onto.empty()) onto = xmesh::app::parse_points(options.onto);
    if (!options.tolerance.empty()) tolerance = xmesh::app::parse_length(options.tolerance);

    const xmesh::project::Comparison comparison = xmesh::project::compare(project, other, tolerance, points, onto);

    if (!comparison.scaled) std::cerr << "warning: the model is unscaled, its sizes mean nothing (see xmesh scale)" << std::endl;
    if (options.common.json) {
        std::cout << xmesh::project::comparison_json(comparison).dump(2) << std::endl;
        return OK;
    }
    for (const auto &[name, line]: xmesh::project::comparison_lines(comparison))
        std::cout << name << ": " << line << std::endl;
    std::cout << comparison.changedFile.string() << std::endl;
    std::cout << comparison.missingFile.string() << std::endl;
    return OK;
}
