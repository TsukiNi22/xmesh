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
##  The steps of a cleanup on the shown model, and the merge of the model of another project
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/geometry/align.hpp"
#include "xmesh/core/mesh/decimate.hpp"
#include "xmesh/core/project/edit.hpp"
#include "xmesh/core/mesh/cleanup.hpp"
#include "xmesh/core/mesh/merge.hpp"
#include "xmesh/core/mesh/solid.hpp"
#include <algorithm>
#include <format>

// Parts of the other pass closer than this share of the diagonal are already there
static constexpr double COVERED = 0.005;

[[noreturn]] static void invalid(const std::string& info)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, info);
}

static std::size_t weight(const xmesh::mesh::Mesh& mesh)
{
    return mesh.triangles.empty() ? mesh.positions.size() : mesh.triangles.size();
}

static xmesh::geometry::Vec3 vector_of(const x::app::Value& value, const std::string& key)
{
    if (!value.contains(key) || !value.at(key).is_array() || value.at(key).size() != 3
        || !std::all_of(value.at(key).begin(), value.at(key).end(), [](const x::app::Value& v) {return v.is_number();}))
        invalid("crop needs low and high, 3 numbers each");
    return {value.at(key).at(0).get<double>(), value.at(key).at(1).get<double>(), value.at(key).at(2).get<double>()};
}

_nodiscard xmesh::project::CleanRequest xmesh::project::clean_request(const x::app::Value& value)
{
    xmesh::project::CleanRequest request;

    if (!value.is_object()) invalid("the steps are given as an object");
    for (const auto &[key, given]: value.items()) {
        if (key == "crop") {
            if (!given.is_object()) invalid("crop needs low and high, 3 numbers each");
            request.crop = xmesh::mesh::Bounds{vector_of(given, "low"), vector_of(given, "high")};
        } else if (key == "faces") {
            if (!given.is_number_unsigned()) invalid("faces is a count of triangles");
            request.faces = given.get<std::size_t>();
        } else if (!given.is_boolean()) {
            invalid("unknown step, or not true / false: " + key);
        } else if (key == "floor") {
            request.floor = given.get<bool>();
        } else if (key == "pieces") {
            request.pieces = given.get<bool>();
        } else if (key == "holes") {
            request.holes = given.get<bool>();
        } else if (key == "smooth") {
            request.smooth = given.get<bool>();
        } else if (key == "solid") {
            request.solid = given.get<bool>();
        } else {
            invalid("unknown step: " + key);
        }
    }
    return request;
}

xmesh::project::CleanReport xmesh::project::clean(const xmesh::project::Project& project, const xmesh::project::CleanRequest& request,
    const xmesh::project::EditProgress& progress, const std::stop_token& stop)
{
    xmesh::project::CleanReport report;

    if (request.empty()) invalid("no cleanup step asked");

    xmesh::mesh::Mesh mesh = project.loadModel();
    std::vector<std::pair<std::string_view, std::function<void(void)>>> steps;

    report.before = weight(mesh);
    if (request.crop) steps.emplace_back("crop", [&](void) {xmesh::mesh::crop(mesh, *request.crop);});
    if (request.floor) steps.emplace_back("floor", [&](void) {
        report.notes.emplace_back(xmesh::mesh::remove_floor(mesh) ? "floor removed" : "no floor found");
    });
    if (request.pieces) steps.emplace_back("pieces", [&](void) {
        report.notes.push_back(std::format("{} loose pieces removed", xmesh::mesh::remove_pieces(mesh)));
    });
    if (request.holes) steps.emplace_back("holes", [&](void) {
        report.notes.push_back(std::format("{} holes closed", xmesh::mesh::fill_holes(mesh)));
    });
    if (request.smooth) steps.emplace_back("smooth", [&](void) {xmesh::mesh::smooth(mesh);});
    if (request.solid) steps.emplace_back("solid", [&](void) {
        mesh = xmesh::mesh::make_solid(mesh);
        report.notes.emplace_back("closed for printing, without texture");
    });
    if (request.faces > 0) steps.emplace_back("decimate", [&](void) {xmesh::mesh::decimate(mesh, request.faces);});

    for (std::size_t i = 0; i < steps.size(); ++i) {
        if (stop.stop_requested()) return report;
        if (progress) progress(i, steps.size(), steps[i].first);
        steps[i].second();
        if (mesh.positions.empty())
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
                std::format("nothing is left after the step {}, the model is unchanged", steps[i].first));
    }
    if (stop.stop_requested()) return report;
    report.after = weight(mesh);
    report.health = xmesh::mesh::inspect(mesh);
    project.saveEdited(mesh);
    if (progress) progress(steps.size(), steps.size(), "saved");
    return report;
}

xmesh::project::Fit xmesh::project::align_pass(xmesh::mesh::Mesh& moving, const xmesh::mesh::Mesh& fixed,
    std::span<const xmesh::geometry::Vec3> points, std::span<const xmesh::geometry::Vec3> onto)
{
    if (points.size() != onto.size() || (!points.empty() && points.size() < 3)) invalid("give 3 pairs of points or more, or none");

    const bool resize = !(fixed.scaled && moving.scaled);
    std::optional<xmesh::geometry::Similarity> start;

    if (!points.empty()) {
        start = xmesh::geometry::align(points, onto, resize);
        if (!start) invalid("the points given are all at one place");
    }

    const std::optional<xmesh::mesh::Alignment> found = xmesh::mesh::icp(moving, fixed, start, resize);

    if (!found && !start)
        invalid("the two passes do not fit: give 3 places seen on both (--points on the other one, --onto on this one)");
    xmesh::mesh::transform(moving, found ? found->similarity : *start);
    return found ? xmesh::project::Fit{found->rms, found->overlap} : xmesh::project::Fit{};
}

xmesh::project::MergeReport xmesh::project::merge(const xmesh::project::Project& project, const xmesh::project::Project& other,
    std::span<const xmesh::geometry::Vec3> points, std::span<const xmesh::geometry::Vec3> onto, const std::stop_token& stop)
{
    if (std::filesystem::equivalent(project.folder(), other.folder())) invalid("a project is not merged with itself");

    xmesh::mesh::Mesh mesh = project.loadModel();
    xmesh::mesh::Mesh added = other.loadModel();
    const xmesh::project::Fit fit = xmesh::project::align_pass(added, mesh, points, onto);
    xmesh::project::MergeReport report = {fit.rms, fit.overlap, 0};

    report.added = xmesh::mesh::merge_pass(mesh, added, xmesh::mesh::bounds(mesh).size().length() * COVERED);
    if (stop.stop_requested()) return report;
    project.saveEdited(mesh);
    return report;
}

_nodiscard std::unique_ptr<x::app::Job> xmesh::project::make_clean_job(const std::filesystem::path& folder,
    const xmesh::project::CleanRequest& request, x::app::JobListener listener)
{
    const std::shared_ptr<xmesh::project::Project> project = std::make_shared<xmesh::project::Project>(folder);
    const x::app::JobWork work = [project, request](x::app::JobControl& control) {
        (void)xmesh::project::clean(*project, request, [&control](const std::size_t done, const std::size_t total, std::string_view step) {
            control.progress(done, total, step);
        }, control.token());
    };

    return std::make_unique<x::app::Job>("clean " + project->name(), work, std::filesystem::path{}, std::move(listener));
}

_nodiscard std::unique_ptr<x::app::Job> xmesh::project::make_merge_job(const std::filesystem::path& folder, const std::filesystem::path& other,
    x::app::JobListener listener)
{
    const std::shared_ptr<xmesh::project::Project> project = std::make_shared<xmesh::project::Project>(folder);
    const std::shared_ptr<xmesh::project::Project> added = std::make_shared<xmesh::project::Project>(other);
    const x::app::JobWork work = [project, added](x::app::JobControl& control) {
        control.progress(0, 1, "fit");
        (void)xmesh::project::merge(*project, *added, {}, {}, control.token());
        control.progress(1, 1, "saved");
    };

    return std::make_unique<x::app::Job>("merge " + added->name() + " into " + project->name(), work, std::filesystem::path{}, std::move(listener));
}
