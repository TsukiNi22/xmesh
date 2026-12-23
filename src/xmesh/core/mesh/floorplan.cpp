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
##  @file floorplan.cpp

File Description:
##  Slice of the triangles by a horizontal plane, chained into outlines and simplified
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/mesh/floorplan.hpp"
#include "xmesh/core/mesh/topology.hpp"
#include <unordered_map>
#include <algorithm>
#include <utility>
#include <array>
#include <cmath>

static constexpr double WALL_CUT = 1.2; // metres above the floor
// Metres, and shares of the diagonal for a model without scale
static constexpr double DETAIL = 0.02;
static constexpr double SHORTEST = 0.15;
static constexpr double DETAIL_SHARE = 0.004;
static constexpr double SHORTEST_SHARE = 0.02;
static constexpr std::size_t BINS = 200;
// A surface this large against the largest one can be the floor
static constexpr double SIGNIFICANT = 0.3;

// Where a triangle edge crosses the plane: both triangles of the edge give the same key
using Crossing = std::uint64_t;
using Segment = std::array<Crossing, 2>;

_nodiscard double xmesh::mesh::floor_height(const xmesh::mesh::Mesh& mesh)
{
    const xmesh::mesh::Bounds box = xmesh::mesh::bounds(mesh);
    const double step = box.size().y / static_cast<double>(BINS);

    if (!(step > 0)) return box.low.y;

    std::array<double, BINS> areas = {};

    for (const xmesh::mesh::Triangle& t: mesh.triangles) {
        const xmesh::geometry::Vec3& a = mesh.positions[t[0]];
        const xmesh::geometry::Vec3 normal = xmesh::geometry::cross(mesh.positions[t[1]] - a, mesh.positions[t[2]] - a);
        const double length = normal.length();

        // Facing up: a ceiling faces down, inside a room as well as outside
        if (!(length > 0) || normal.y / length < 0.9) continue;

        const double middle = (a.y + mesh.positions[t[1]].y + mesh.positions[t[2]].y) / 3.0;
        const double bin = std::clamp((middle - box.low.y) / step, 0.0, static_cast<double>(BINS - 1));

        areas[static_cast<std::size_t>(bin)] += length / 2.0;
    }

    const double largest = *std::max_element(areas.begin(), areas.end());

    if (!(largest > 0)) return box.low.y;
    for (std::size_t i = 0; i < BINS; ++i) {
        if (areas[i] >= largest * SIGNIFICANT) return box.low.y + (static_cast<double>(i) + 0.5) * step;
    }
    return box.low.y;
}

static double distance_to(const xmesh::mesh::Point2& p, const xmesh::mesh::Point2& a, const xmesh::mesh::Point2& b)
{
    const double dx = b.x - a.x;
    const double dy = b.y - a.y;
    const double length = dx * dx + dy * dy;
    const double t = length > 0 ? std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / length, 0.0, 1.0) : 0.0;

    return std::hypot(p.x - a.x - t * dx, p.y - a.y - t * dy);
}

// Douglas-Peucker, without recursion: an outline can have thousands of points
static xmesh::mesh::Outline simplified(const xmesh::mesh::Outline& outline, const double tolerance)
{
    if (outline.size() < 3) return outline;

    std::vector<bool> keep(outline.size(), false);
    std::vector<std::pair<std::size_t, std::size_t>> spans = {{0, outline.size() - 1}};
    xmesh::mesh::Outline result;

    keep.front() = true;
    keep.back() = true;
    while (!spans.empty()) {
        const auto [first, last] = spans.back();
        double farthest = 0.0;
        std::size_t at = first;

        spans.pop_back();
        for (std::size_t i = first + 1; i < last; ++i) {
            const double distance = distance_to(outline[i], outline[first], outline[last]);

            if (distance > farthest) {
                farthest = distance;
                at = i;
            }
        }
        if (farthest <= tolerance) continue;
        keep[at] = true;
        spans.emplace_back(first, at);
        spans.emplace_back(at, last);
    }
    for (std::size_t i = 0; i < outline.size(); ++i) {
        if (keep[i]) result.push_back(outline[i]);
    }
    return result;
}

// Segments joined end to end: the open lines first, what is left are loops
static std::vector<xmesh::mesh::Outline> chain(const std::vector<Segment>& segments,
    const std::unordered_map<Crossing, xmesh::mesh::Point2>& points)
{
    std::unordered_map<Crossing, std::vector<std::size_t>> at;
    std::vector<bool> used(segments.size(), false);
    std::vector<xmesh::mesh::Outline> result;

    for (std::size_t i = 0; i < segments.size(); ++i) {
        at[segments[i][0]].push_back(i);
        at[segments[i][1]].push_back(i);
    }

    const auto walk = [&](std::size_t i, Crossing from) { // xstyle: ignore CPP-AUTO (closure over locals: its type cannot be written)
        xmesh::mesh::Outline outline = {points.at(from)};

        while (true) {
            used[i] = true;
            from = segments[i][0] == from ? segments[i][1] : segments[i][0];
            outline.push_back(points.at(from));

            const std::vector<std::size_t>& next = at.at(from);
            const auto found = std::find_if(next.begin(), next.end(), [&used](const std::size_t n) {return !used[n];});

            // The end of the line, or the loop is back at its start
            if (found == next.end()) break;
            i = *found;
        }
        result.push_back(std::move(outline));
    };

    for (std::size_t i = 0; i < segments.size(); ++i) {
        for (const Crossing end: segments[i]) {
            if (!used[i] && at.at(end).size() == 1) walk(i, end);
        }
    }
    for (std::size_t i = 0; i < segments.size(); ++i) {
        if (!used[i]) walk(i, segments[i][0]);
    }
    return result;
}

_nodiscard xmesh::mesh::FloorPlan xmesh::mesh::floor_plan(const xmesh::mesh::Mesh& mesh, const std::optional<double>& height)
{
    if (mesh.triangles.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "a floor plan needs a mesh, not a point cloud");
    if (height && !(*height > 0))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "the height of the cut is above 0");

    // Points doubled along the seams of the textures would cut the outlines there
    xmesh::mesh::Mesh welded;

    welded.positions = mesh.positions;
    welded.triangles = mesh.triangles;
    xmesh::mesh::weld(welded);

    const xmesh::mesh::Bounds box = xmesh::mesh::bounds(welded);
    const double diagonal = box.size().length();
    xmesh::mesh::FloorPlan plan;

    plan.scaled = mesh.scaled;
    plan.floor = xmesh::mesh::floor_height(welded);

    const double above = box.high.y - plan.floor;

    plan.cut = height.value_or(mesh.scaled && above > WALL_CUT ? WALL_CUT : above / 2.0);

    const double level = plan.floor + plan.cut;
    std::unordered_map<Crossing, xmesh::mesh::Point2> points;
    std::vector<Segment> segments;

    for (const xmesh::mesh::Triangle& t: welded.triangles) {
        Segment segment = {};
        std::size_t found = 0;

        for (std::size_t side = 0; side < 3; ++side) {
            std::uint32_t a = t[side];
            std::uint32_t b = t[(side + 1) % 3];

            if (a > b) std::swap(a, b);

            const xmesh::geometry::Vec3& low = welded.positions[a];
            const xmesh::geometry::Vec3& high = welded.positions[b];

            // A point on the plane counts as above it: exactly 2 sides of a cut triangle cross
            if ((low.y >= level) == (high.y >= level) || found == 2) continue;

            const double s = (level - low.y) / (high.y - low.y);
            const Crossing key = (static_cast<Crossing>(a) << 32) | b;

            points.emplace(key, xmesh::mesh::Point2{low.x + s * (high.x - low.x), low.z + s * (high.z - low.z)});
            segment[found++] = key;
        }
        if (found == 2) segments.push_back(segment);
    }

    const double detail = mesh.scaled ? DETAIL : diagonal * DETAIL_SHARE;
    const double shortest = mesh.scaled ? SHORTEST : diagonal * SHORTEST_SHARE;

    for (const xmesh::mesh::Outline& outline: chain(segments, points)) {
        double length = 0.0;

        for (std::size_t i = 1; i < outline.size(); ++i)
            length += std::hypot(outline[i].x - outline[i - 1].x, outline[i].y - outline[i - 1].y);
        if (length >= shortest) plan.walls.push_back(simplified(outline, detail));
    }
    if (plan.walls.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "nothing to draw at this height, try another one");

    plan.low = plan.walls.front().front();
    plan.high = plan.low;
    for (const xmesh::mesh::Outline& outline: plan.walls) {
        for (const xmesh::mesh::Point2& p: outline) {
            plan.low = {std::min(plan.low.x, p.x), std::min(plan.low.y, p.y)};
            plan.high = {std::max(plan.high.x, p.x), std::max(plan.high.y, p.y)};
        }
    }
    return plan;
}
