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
##  Point to surface distances through samples of the triangles, and their colours
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/geometry/PointTree.hpp"
#include "xmesh/core/geometry/triangle.hpp"
#include "xmesh/core/mesh/compare.hpp"
#include <algorithm>
#include <numeric>
#include <cmath>

// Spacing of the samples, share of the diagonal of the reference
static constexpr double SPACING = 0.002;
// More samples than this: they are spread wider
static constexpr std::size_t MOST = 3'000'000;
static constexpr double GOOD[3] = {46, 160, 87};
static constexpr double MIDDLE[3] = {224, 190, 40};
static constexpr double BAD[3] = {207, 62, 54};

[[noreturn]] static void invalid(const std::string& info)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, info);
}

// Cuts of the longest side of a triangle so that its samples are `spacing` apart at most
static std::size_t cuts(const xmesh::mesh::Mesh& mesh, const xmesh::mesh::Triangle& t, const double spacing)
{
    const xmesh::geometry::Vec3& a = mesh.positions[t[0]];
    const xmesh::geometry::Vec3& b = mesh.positions[t[1]];
    const xmesh::geometry::Vec3& c = mesh.positions[t[2]];
    const double longest = std::max({(b - a).length(), (c - b).length(), (a - c).length()});

    return static_cast<std::size_t>(std::clamp(std::ceil(longest / spacing), 1.0, 1000.0));
}

_nodiscard std::vector<double> xmesh::mesh::surface_distances(const xmesh::mesh::Mesh& compared, const xmesh::mesh::Mesh& reference)
{
    if (compared.positions.empty() || reference.positions.empty()) invalid("an empty scan is not compared");

    std::vector<xmesh::geometry::Vec3> samples;
    std::vector<std::uint32_t> owners; // triangle of each sample
    double spacing = xmesh::mesh::bounds(reference).size().length() * SPACING;

    while (spacing > 0) {
        std::size_t count = 0;

        for (const xmesh::mesh::Triangle& t: reference.triangles) {
            const std::size_t n = cuts(reference, t, spacing);

            count += (n + 1) * (n + 2) / 2;
        }
        // Twice as many triangles as the limit: no spacing gets under it
        if (count <= std::max(MOST, reference.triangles.size() * 6)) break;
        spacing *= 1.5;
    }
    if (reference.triangles.empty() || !(spacing > 0)) {
        samples = reference.positions;
    } else {
        for (std::size_t i = 0; i < reference.triangles.size(); ++i) {
            const xmesh::mesh::Triangle& t = reference.triangles[i];
            const xmesh::geometry::Vec3& a = reference.positions[t[0]];
            const xmesh::geometry::Vec3 ab = reference.positions[t[1]] - a;
            const xmesh::geometry::Vec3 ac = reference.positions[t[2]] - a;
            const std::size_t n = cuts(reference, t, spacing);
            const double step = 1.0 / static_cast<double>(n);

            for (std::size_t u = 0; u <= n; ++u) {
                for (std::size_t v = 0; u + v <= n; ++v) {
                    samples.push_back(a + ab * (static_cast<double>(u) * step) + ac * (static_cast<double>(v) * step));
                    owners.push_back(static_cast<std::uint32_t>(i));
                }
            }
        }
    }

    const xmesh::geometry::PointTree tree(std::move(samples));
    std::vector<double> distances;

    distances.reserve(compared.positions.size());
    for (const xmesh::geometry::Vec3& p: compared.positions) {
        const std::optional<xmesh::geometry::Nearest> found = tree.nearest(p);

        if (!found) invalid("a scan with coordinates that are not finite is not compared");

        double distance = found->distance;

        // The exact distance to the triangle of the nearest sample
        if (!owners.empty()) {
            const xmesh::mesh::Triangle& t = reference.triangles[owners[found->index]];
            const xmesh::geometry::Vec3 on = closest_on_triangle(p, reference.positions[t[0]], reference.positions[t[1]], reference.positions[t[2]]);

            distance = std::min(distance, (p - on).length());
        }
        distances.push_back(distance);
    }
    return distances;
}

_nodiscard xmesh::mesh::Deviation xmesh::mesh::deviation(std::span<const double> distances, const double tolerance)
{
    if (distances.empty()) invalid("no distance");
    if (!(tolerance > 0)) invalid("the tolerance is above 0");

    std::vector<double> sorted(distances.begin(), distances.end());

    std::sort(sorted.begin(), sorted.end());

    const std::size_t count = sorted.size();
    xmesh::mesh::Deviation result;

    result.mean = std::accumulate(sorted.begin(), sorted.end(), 0.0) / static_cast<double>(count);
    result.median = sorted[count / 2];
    result.high = sorted[static_cast<std::size_t>(static_cast<double>(count - 1) * 0.95)];
    result.largest = sorted.back();
    result.within = static_cast<double>(std::upper_bound(sorted.begin(), sorted.end(), tolerance) - sorted.begin())
        / static_cast<double>(count);
    return result;
}

static xmesh::mesh::Color ramp(const double distance, const double tolerance)
{
    // 0 up to the tolerance, 1 at twice, 2 from 3 times
    const double s = std::clamp(distance / tolerance - 1.0, 0.0, 2.0);
    const double* from = s < 1.0 ? GOOD : MIDDLE;
    const double* to = s < 1.0 ? MIDDLE : BAD;
    const double f = s < 1.0 ? s : s - 1.0;
    xmesh::mesh::Color color = {};

    for (std::size_t i = 0; i < 3; ++i)
        color[i] = static_cast<std::uint8_t>(std::lround(from[i] + (to[i] - from[i]) * f));
    return color;
}

_nodiscard xmesh::mesh::Mesh xmesh::mesh::heat_map(const xmesh::mesh::Mesh& mesh, std::span<const double> distances, const double tolerance)
{
    if (distances.size() != mesh.positions.size()) invalid("one distance per point is expected");
    if (!(tolerance > 0)) invalid("the tolerance is above 0");

    xmesh::mesh::Mesh result;

    result.positions = mesh.positions;
    result.triangles = mesh.triangles;
    result.scaled = mesh.scaled;
    result.colors.reserve(distances.size());
    for (const double distance: distances)
        result.colors.push_back(ramp(distance, tolerance));
    return result;
}
