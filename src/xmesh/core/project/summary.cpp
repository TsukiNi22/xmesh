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
##  @file summary.cpp

File Description:
##  Gather and word the state of a project
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/project/summary.hpp"
#include "xmesh/core/capture/Capture.hpp"
#include "xmesh/core/mesh/Mesh.hpp"
#include <algorithm>
#include <format>

_nodiscard xmesh::project::Summary xmesh::project::summarize(const xmesh::project::Project& project, const bool withModel)
{
    const xmesh::capture::Capture capture = project.capture();
    xmesh::project::Summary summary;

    summary.name = project.name();
    summary.mode = xmesh::capture::mode_name(capture.mode);
    summary.photos = xmesh::capture::list_images(capture).size();
    summary.built = project.hasModel();
    summary.edited = project.edited();
    summary.splats = project.hasSplats();
    summary.estimate = project.estimate();
    if (!withModel || !summary.built) return summary;

    const xmesh::mesh::Mesh mesh = project.loadModel();

    summary.vertices = mesh.positions.size();
    summary.triangles = mesh.triangles.size();
    summary.size = xmesh::mesh::bounds(mesh).size();
    return summary;
}

_nodiscard x::app::Value xmesh::project::summary_json(const xmesh::project::Summary& summary)
{
    x::app::Value value = {
        {"name", summary.name},
        {"mode", summary.mode},
        {"photos", summary.photos},
        {"built", summary.built},
        {"edited", summary.edited},
        {"splats", summary.splats},
        {"scale", {
            {"source", xmesh::scale::source_name(summary.estimate.source)},
            {"factor", summary.estimate.factor},
            {"residual", summary.estimate.residual},
            {"measures", summary.estimate.measures},
            {"warnings", summary.estimate.warnings},
        }},
    };

    if (summary.vertices > 0)
        value["model"] = {
            {"vertices", summary.vertices},
            {"triangles", summary.triangles},
            {"size", {summary.size.x, summary.size.y, summary.size.z}},
        };
    return value;
}

_nodiscard std::string xmesh::project::size_text(const xmesh::project::Summary& summary)
{
    const double largest = std::max({summary.size.x, summary.size.y, summary.size.z});

    if (!summary.scaled()) return "unscaled";

    // Rooms in metres, objects in centimetres
    if (largest >= 2.0) return std::format("{:.2f} x {:.2f} x {:.2f} m", summary.size.x, summary.size.y, summary.size.z);
    return std::format("{:.1f} x {:.1f} x {:.1f} cm", summary.size.x * 100, summary.size.y * 100, summary.size.z * 100);
}

_nodiscard std::string xmesh::project::summary_text(const xmesh::project::Summary& summary)
{
    std::string text = std::format("name: {}\nmode: {}\nphotos: {}\nmodel: {}\n", summary.name, summary.mode, summary.photos,
        summary.built ? (summary.edited ? "built, edited" : "built") : "not built");

    if (summary.splats) text += "splats: trained\n";
    if (summary.vertices > 0) text += std::format("vertices: {}\ntriangles: {}\nsize: {}\n", summary.vertices, summary.triangles, xmesh::project::size_text(summary));
    std::string warnings;

    for (const std::string& warning: summary.estimate.warnings)
        warnings += "warning: " + warning + "\n";
    if (!summary.scaled()) return text + "scale: unscaled\n" + warnings;
    text += std::format("scale: {} ({} measure{}", xmesh::scale::source_name(summary.estimate.source), summary.estimate.measures,
        summary.estimate.measures > 1 ? "s" : "");
    // One measure: nothing to compare it with
    if (summary.estimate.measures > 1) text += std::format(", worst gap {:.1f} mm", summary.estimate.residual * 1000);
    return text + ")\n" + warnings;
}
