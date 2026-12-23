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
##  @file cleanup.cpp

File Description:
##  The cleanup steps, each one usable alone
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/geometry/align.hpp"
#include "xmesh/core/mesh/topology.hpp"
#include "xmesh/core/mesh/cleanup.hpp"
#include <unordered_map>
#include <algorithm>
#include <cmath>

// Steps of Taubin: the second one gives back what the first one shrank
static constexpr double SHRINK = 0.5;
static constexpr double GROW = -0.53;

static bool inside(const xmesh::mesh::Bounds& box, const xmesh::geometry::Vec3& p)
{
    return p.x >= box.low.x && p.x <= box.high.x && p.y >= box.low.y && p.y <= box.high.y && p.z >= box.low.z && p.z <= box.high.z;
}

// Keeps the triangles, or the points of a cloud, whose points all pass
template<typename Test>
static void keep_points(xmesh::mesh::Mesh& mesh, const Test& test)
{
    if (!mesh.triangles.empty()) {
        std::vector<bool> keep(mesh.triangles.size());

        for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
            const xmesh::mesh::Triangle& t = mesh.triangles[i];

            keep[i] = test(mesh.positions[t[0]]) && test(mesh.positions[t[1]]) && test(mesh.positions[t[2]]);
        }
        xmesh::mesh::keep_triangles(mesh, keep);
        return;
    }

    const bool colored = mesh.colored();
    std::size_t out = 0;

    for (std::size_t i = 0; i < mesh.positions.size(); ++i) {
        if (!test(mesh.positions[i])) continue;
        mesh.positions[out] = mesh.positions[i];
        if (colored) mesh.colors[out] = mesh.colors[i];
        ++out;
    }
    mesh.positions.resize(out);
    if (colored) mesh.colors.resize(out);
}

void xmesh::mesh::crop(xmesh::mesh::Mesh& mesh, const xmesh::mesh::Bounds& box)
{
    keep_points(mesh, [&box](const xmesh::geometry::Vec3& p) {return inside(box, p);});
}

_nodiscard bool xmesh::mesh::remove_floor(xmesh::mesh::Mesh& mesh)
{
    const xmesh::mesh::Bounds box = xmesh::mesh::bounds(mesh);
    const xmesh::geometry::Vec3 size = box.size();
    const double tolerance = size.length() * 0.008;
    std::vector<xmesh::geometry::Vec3> low;

    // The floor is looked for in the lower part only: a table top is not taken for it
    for (const xmesh::geometry::Vec3& p: mesh.positions)
        if (p.y <= box.low.y + size.y * 0.3) low.push_back(p);

    std::optional<xmesh::geometry::Plane> plane = xmesh::geometry::fit_plane(low, tolerance);

    if (!plane || std::abs(plane->normal.y) < 0.9) return false;
    if (plane->normal.y < 0) plane = xmesh::geometry::Plane{plane->normal * -1.0, -plane->offset};

    std::size_t held = 0;

    for (const xmesh::geometry::Vec3& p: low)
        if (std::abs(plane->distance(p)) <= tolerance) ++held;
    // The bottom of the object itself is small beside the ground around it
    if (held < mesh.positions.size() / 20) return false;

    keep_points(mesh, [&plane, tolerance](const xmesh::geometry::Vec3& p) {return plane->distance(p) > tolerance;});
    return true;
}

std::size_t xmesh::mesh::remove_pieces(xmesh::mesh::Mesh& mesh, const double fraction)
{
    if (mesh.triangles.empty()) return 0;

    const std::vector<std::uint32_t> piece = xmesh::mesh::pieces(mesh);
    std::vector<std::size_t> count(*std::max_element(piece.begin(), piece.end()) + 1u, 0);

    for (const std::uint32_t id: piece)
        ++count[id];

    const double least = static_cast<double>(*std::max_element(count.begin(), count.end())) * fraction;
    const std::size_t removed = static_cast<std::size_t>(std::count_if(count.begin(), count.end(),
        [least](const std::size_t n) {return static_cast<double>(n) < least;}));
    std::vector<bool> keep(mesh.triangles.size());

    for (std::size_t i = 0; i < mesh.triangles.size(); ++i)
        keep[i] = static_cast<double>(count[piece[i]]) >= least;
    if (removed > 0) xmesh::mesh::keep_triangles(mesh, keep);
    return removed;
}

std::size_t xmesh::mesh::fill_holes(xmesh::mesh::Mesh& mesh, const std::size_t limit)
{
    xmesh::mesh::weld(mesh); // a seam of the texture is not a hole

    const std::vector<std::vector<std::uint32_t>> loops = xmesh::mesh::boundary_loops(mesh);
    const bool textured = mesh.textured();
    const bool colored = mesh.colored();
    const bool materials = mesh.materials.size() == mesh.triangles.size();
    std::unordered_map<std::uint64_t, std::pair<std::size_t, std::size_t>> corner; // <edge, <triangle, corner of its start>>
    std::size_t filled = 0;

    for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
        for (std::size_t c = 0; c < 3; ++c)
            corner[(static_cast<std::uint64_t>(mesh.triangles[i][c]) << 32) | mesh.triangles[i][(c + 1) % 3]] = {i, c};
    }
    for (const std::vector<std::uint32_t>& loop: loops) {
        if (limit > 0 && loop.size() > limit) continue;

        const std::uint32_t centre = static_cast<std::uint32_t>(mesh.positions.size());
        const double share = 1.0 / static_cast<double>(loop.size());
        xmesh::geometry::Vec3 middle;
        std::array<double, 3> tint = {0.0, 0.0, 0.0};

        for (const std::uint32_t i: loop) {
            middle = middle + mesh.positions[i] * share;
            for (std::size_t k = 0; colored && k < 3; ++k)
                tint[k] += mesh.colors[i][k] * share;
        }
        // A border of 3 edges is one triangle, without a new point
        if (loop.size() > 3) {
            mesh.positions.push_back(middle);
            if (colored) mesh.colors.push_back({static_cast<std::uint8_t>(tint[0]), static_cast<std::uint8_t>(tint[1]), static_cast<std::uint8_t>(tint[2])});
        }
        for (std::size_t i = 0; i < loop.size(); ++i) {
            const std::uint32_t a = loop[i];
            const std::uint32_t b = loop[(i + 1) % loop.size()];
            const std::pair<std::size_t, std::size_t> beside = corner.at((static_cast<std::uint64_t>(a) << 32) | b);

            // Turned against the edge of its neighbour: the same side is outside
            mesh.triangles.push_back({b, a, loop.size() > 3 ? centre : loop[(i + 2) % loop.size()]});
            if (materials) mesh.materials.push_back(mesh.materials[beside.first]);
            if (textured) {
                const xmesh::mesh::Uv atA = mesh.uvs[beside.first * 3 + beside.second];
                const xmesh::mesh::Uv atB = mesh.uvs[beside.first * 3 + (beside.second + 1) % 3];

                mesh.uvs.insert(mesh.uvs.end(), {atB, atA, atA});
            }
            if (loop.size() == 3) break;
        }
        ++filled;
    }
    return filled;
}

void xmesh::mesh::smooth(xmesh::mesh::Mesh& mesh, const std::size_t iterations)
{
    std::vector<std::vector<std::uint32_t>> near(mesh.positions.size());
    std::vector<bool> border(mesh.positions.size(), false);

    for (const xmesh::mesh::Triangle& t: mesh.triangles) {
        for (std::size_t c = 0; c < 3; ++c) {
            near[t[c]].push_back(t[(c + 1) % 3]);
            near[t[c]].push_back(t[(c + 2) % 3]);
        }
    }
    for (std::vector<std::uint32_t>& list: near) {
        std::sort(list.begin(), list.end());
        list.erase(std::unique(list.begin(), list.end()), list.end());
    }
    for (const std::vector<std::uint32_t>& loop: xmesh::mesh::boundary_loops(mesh)) {
        for (const std::uint32_t i: loop)
            border[i] = true;
    }

    std::vector<xmesh::geometry::Vec3> next = mesh.positions;

    for (std::size_t pass = 0; pass < iterations * 2; ++pass) {
        const double weight = pass % 2 == 0 ? SHRINK : GROW;

        for (std::size_t i = 0; i < mesh.positions.size(); ++i) {
            if (border[i] || near[i].empty()) continue;

            xmesh::geometry::Vec3 mean;

            for (const std::uint32_t n: near[i])
                mean = mean + mesh.positions[n] * (1.0 / static_cast<double>(near[i].size()));
            next[i] = mesh.positions[i] + (mean - mesh.positions[i]) * weight;
        }
        mesh.positions = next;
    }
}
