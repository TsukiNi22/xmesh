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
##  Loads two models, aligns the second on the first and writes what differs
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/project/compare.hpp"
#include "xmesh/core/export/formats.hpp"
#include "xmesh/core/scale/limits.hpp"
#include "xmesh/core/project/edit.hpp"
#include "xmesh/core/project/job.hpp"
#include "xmesh/core/mesh/merge.hpp"
#include "x/app/paths/files.hpp"
#include <format>

// Default tolerance, share of the diagonal of the first scan
static constexpr double TOLERANCE = 0.005;

static x::app::Value deviation_json(const xmesh::mesh::Deviation& deviation)
{
    return {{"mean", deviation.mean}, {"median", deviation.median}, {"high", deviation.high},
        {"largest", deviation.largest}, {"within", deviation.within}};
}

static std::string deviation_text(const xmesh::mesh::Deviation& deviation, const bool scaled)
{
    return std::format("{:.0f}% within tolerance, median {}, 95% under {}, largest {}", deviation.within * 100.0,
        xmesh::mesh::length_text(deviation.median, scaled), xmesh::mesh::length_text(deviation.high, scaled),
        xmesh::mesh::length_text(deviation.largest, scaled));
}

xmesh::project::Comparison xmesh::project::compare(const xmesh::project::Project& project, const xmesh::project::Project& other,
    const std::optional<double>& tolerance, std::span<const xmesh::geometry::Vec3> points,
    std::span<const xmesh::geometry::Vec3> onto, const std::stop_token& stop)
{
    if (std::filesystem::equivalent(project.folder(), other.folder()))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "a project is not compared with itself");
    if (tolerance && !(*tolerance > 0))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "the tolerance is above 0");

    const xmesh::mesh::Mesh first = project.loadModel();
    xmesh::mesh::Mesh second = other.loadModel();
    const bool both = first.scaled && second.scaled;
    const xmesh::project::Fit fit = xmesh::project::align_pass(second, first, points, onto);
    xmesh::project::Comparison result;

    result.other = other.name();
    result.rms = fit.rms;
    result.overlap = fit.overlap;
    result.scaled = first.scaled;
    result.tolerance = tolerance.value_or(xmesh::mesh::bounds(first).size().length() * TOLERANCE);
    result.changedFile = project.compareFolder() / (other.name() + ".ply");
    result.missingFile = project.compareFolder() / (other.name() + "-missing.ply");
    if (stop.stop_requested()) return result;

    // A second fit, free to resize, only tells the size difference: the scan stays as its own scale says
    if (both) {
        const std::optional<xmesh::mesh::Alignment> sized = xmesh::mesh::icp(second, first, xmesh::geometry::Similarity{}, true);

        if (sized && sized->similarity.scale > 0) result.sizeDifference = 1.0 / sized->similarity.scale - 1.0;
        if (stop.stop_requested()) return result;
    }

    const std::vector<double> changed = xmesh::mesh::surface_distances(second, first);

    if (stop.stop_requested()) return result;

    const std::vector<double> missing = xmesh::mesh::surface_distances(first, second);

    result.changed = xmesh::mesh::deviation(changed, result.tolerance);
    result.missing = xmesh::mesh::deviation(missing, result.tolerance);
    if (stop.stop_requested()) return result;
    std::filesystem::create_directories(project.compareFolder());
    x::app::write_file(result.changedFile, xmesh::io::write_ply(xmesh::mesh::heat_map(second, changed, result.tolerance)));
    x::app::write_file(result.missingFile, xmesh::io::write_ply(xmesh::mesh::heat_map(first, missing, result.tolerance)));
    x::app::write_file(project.compareFolder() / (other.name() + ".json"), xmesh::project::comparison_json(result).dump(4));
    return result;
}

_nodiscard std::string xmesh::project::size_difference_text(const double difference)
{
    std::string text = std::format("sizes differ by {:.1f} %", std::abs(difference) * 100.0);

    if (std::abs(difference) > xmesh::scale::SIZE_DIFFERENCE)
        text += std::format(", over {:.0f} % ({} scan larger): check the scale of both", xmesh::scale::SIZE_DIFFERENCE * 100.0,
            difference > 0 ? "other" : "this");
    return text;
}

_nodiscard std::vector<xmesh::mesh::Line> xmesh::project::comparison_lines(const xmesh::project::Comparison& comparison)
{
    std::vector<xmesh::mesh::Line> lines = {
        {"alignment", std::format("gap {}, {:.0f}% seen by both", xmesh::mesh::length_text(comparison.rms, comparison.scaled),
            comparison.overlap * 100.0)},
        {"tolerance", xmesh::mesh::length_text(comparison.tolerance, comparison.scaled)},
        {"new or moved", deviation_text(comparison.changed, comparison.scaled)},
        {"gone or unseen", deviation_text(comparison.missing, comparison.scaled)},
    };

    if (comparison.sizeDifference) lines.push_back({"size", xmesh::project::size_difference_text(*comparison.sizeDifference)});
    return lines;
}

_nodiscard x::app::Value xmesh::project::comparison_json(const xmesh::project::Comparison& comparison)
{
    x::app::Value value = {{"other", comparison.other}, {"rms", comparison.rms}, {"overlap", comparison.overlap},
        {"tolerance", comparison.tolerance}, {"scaled", comparison.scaled},
        {"changed", deviation_json(comparison.changed)}, {"missing", deviation_json(comparison.missing)},
        {"changedFile", comparison.changedFile.string()}, {"missingFile", comparison.missingFile.string()}};

    if (comparison.sizeDifference) {
        value["sizeDifference"] = *comparison.sizeDifference;
        value["sizeText"] = xmesh::project::size_difference_text(*comparison.sizeDifference);
    }
    return value;
}

_nodiscard std::unique_ptr<x::app::Job> xmesh::project::make_compare_job(const std::filesystem::path& folder,
    const std::filesystem::path& other, const std::optional<double>& tolerance, x::app::JobListener listener,
    std::shared_ptr<xmesh::project::Comparison> result)
{
    const std::shared_ptr<xmesh::project::Project> project = std::make_shared<xmesh::project::Project>(folder);
    const std::shared_ptr<xmesh::project::Project> second = std::make_shared<xmesh::project::Project>(other);
    const x::app::JobWork work = [project, second, tolerance, result](x::app::JobControl& control) {
        control.progress(0, 1, "fit");

        const xmesh::project::Comparison made = xmesh::project::compare(*project, *second, tolerance, {}, {}, control.token());

        if (result) *result = made;
        control.progress(1, 1, "saved");
    };

    return xmesh::project::make_job("compare " + second->name() + " with " + project->name(), work, {}, std::move(listener));
}
