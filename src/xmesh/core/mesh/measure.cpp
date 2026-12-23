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
##  @file measure.cpp

File Description:
##  Lengths, areas and volumes of picked points and of a whole model
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/mesh/topology.hpp"
#include "xmesh/core/mesh/measure.hpp"
#include <algorithm>
#include <format>
#include <cmath>

[[noreturn]] static void invalid(const std::string& info)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, info);
}

static bool is_finite(const xmesh::geometry::Vec3& point)
{
    return std::isfinite(point.x) && std::isfinite(point.y) && std::isfinite(point.z);
}

_nodiscard xmesh::mesh::Measure xmesh::mesh::measure(std::span<const xmesh::geometry::Vec3> points,
    const std::optional<xmesh::geometry::Vec3>& height)
{
    if (points.size() < 2) invalid("a measure needs 2 points or more");
    if (height && points.size() < 3) invalid("a height is taken above an outline of 3 points or more");
    if (!std::ranges::all_of(points, is_finite) || (height && !is_finite(*height))) invalid("a coordinate is not a number");

    xmesh::mesh::Measure result;

    result.points = points.size();
    for (std::size_t i = 1; i < points.size(); ++i)
        result.length += (points[i] - points[i - 1]).length();
    if (points.size() < 3) return result;

    // Vector area of Newell around the centre: its length is the area, its direction the normal
    xmesh::geometry::Vec3 centre;
    xmesh::geometry::Vec3 sum;

    for (const xmesh::geometry::Vec3& point: points)
        centre = centre + point * (1.0 / static_cast<double>(points.size()));
    for (std::size_t i = 0; i < points.size(); ++i)
        sum = sum + cross(points[i] - centre, points[(i + 1) % points.size()] - centre);

    result.perimeter = result.length + (points.front() - points.back()).length();
    result.area = sum.length() / 2.0;
    if (!height) return result;

    result.height = std::abs(dot(*height - centre, normalized(sum)));
    result.volume = *result.area * *result.height;
    return result;
}

_nodiscard xmesh::mesh::Figures xmesh::mesh::figures(const xmesh::mesh::Mesh& mesh)
{
    xmesh::mesh::Figures result;
    xmesh::mesh::Mesh welded;

    for (const xmesh::mesh::Triangle& triangle: mesh.triangles) {
        const xmesh::geometry::Vec3& a = mesh.positions[triangle[0]];

        result.surface += cross(mesh.positions[triangle[1]] - a, mesh.positions[triangle[2]] - a).length() / 2.0;
    }

    // The seams of a texture split the points: welded back before looking for an open border
    welded.positions = mesh.positions;
    welded.triangles = mesh.triangles;
    xmesh::mesh::weld(welded);
    if (!xmesh::mesh::inspect(welded).watertight()) return result;

    // Sum of the signed tetrahedra to one point of the model (near ones keep their precision)
    const xmesh::geometry::Vec3 origin = welded.positions.front();
    double volume = 0.0;

    for (const xmesh::mesh::Triangle& triangle: welded.triangles)
        volume += dot(welded.positions[triangle[0]] - origin,
            cross(welded.positions[triangle[1]] - origin, welded.positions[triangle[2]] - origin)) / 6.0;
    result.volume = std::abs(volume);
    return result;
}

_nodiscard std::string xmesh::mesh::length_text(const double value, const bool scaled)
{
    if (!scaled) return std::format("{:.3f} units", value);
    if (value >= 1.0) return std::format("{:.3f} m", value);
    return std::format("{:.1f} cm", value * 100);
}

_nodiscard std::string xmesh::mesh::area_text(const double value, const bool scaled)
{
    if (!scaled) return std::format("{:.3f} units²", value);
    if (value >= 0.1) return std::format("{:.2f} m²", value);
    return std::format("{:.1f} cm²", value * 1e4);
}

_nodiscard std::string xmesh::mesh::volume_text(const double value, const bool scaled)
{
    if (!scaled) return std::format("{:.3f} units³", value);
    if (value >= 0.1) return std::format("{:.3f} m³", value);
    if (value >= 0.001) return std::format("{:.2f} L", value * 1e3);
    return std::format("{:.1f} cm³", value * 1e6);
}

_nodiscard std::vector<xmesh::mesh::Line> xmesh::mesh::measure_lines(const xmesh::mesh::Measure& measure, const bool scaled)
{
    std::vector<xmesh::mesh::Line> lines = {{"length", xmesh::mesh::length_text(measure.length, scaled)}};

    if (measure.perimeter) lines.emplace_back("perimeter", xmesh::mesh::length_text(*measure.perimeter, scaled));
    if (measure.area) lines.emplace_back("area", xmesh::mesh::area_text(*measure.area, scaled));
    if (measure.height) lines.emplace_back("height", xmesh::mesh::length_text(*measure.height, scaled));
    if (measure.volume) lines.emplace_back("volume", xmesh::mesh::volume_text(*measure.volume, scaled));
    return lines;
}

_nodiscard std::vector<xmesh::mesh::Line> xmesh::mesh::figure_lines(const xmesh::mesh::Figures& figures, const bool scaled)
{
    std::vector<xmesh::mesh::Line> lines = {{"surface", xmesh::mesh::area_text(figures.surface, scaled)}};

    if (figures.volume) lines.emplace_back("volume", xmesh::mesh::volume_text(*figures.volume, scaled));
    return lines;
}

_nodiscard x::app::Value xmesh::mesh::measure_json(const xmesh::mesh::Measure& measure, const bool scaled)
{
    x::app::Value value = {{"scaled", scaled}, {"points", measure.points}, {"length", measure.length}};

    if (measure.perimeter) value["perimeter"] = *measure.perimeter;
    if (measure.area) value["area"] = *measure.area;
    if (measure.height) value["height"] = *measure.height;
    if (measure.volume) value["volume"] = *measure.volume;
    return value;
}

_nodiscard x::app::Value xmesh::mesh::figures_json(const xmesh::mesh::Figures& figures, const bool scaled)
{
    x::app::Value value = {{"scaled", scaled}, {"surface", figures.surface}, {"volume", nullptr}};

    if (figures.volume) value["volume"] = *figures.volume;
    return value;
}
