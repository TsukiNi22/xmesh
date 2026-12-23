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
##  @file topology.cpp

File Description:
##  Weld, pieces and borders, on the edges of the triangles
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/mesh/topology.hpp"
#include <unordered_map>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <map>

// A directed edge in one number
static std::uint64_t edge_key(const std::uint32_t from, const std::uint32_t to)
{
    return (static_cast<std::uint64_t>(from) << 32) | to;
}

void xmesh::mesh::weld(xmesh::mesh::Mesh& mesh, const double tolerance)
{
    std::map<std::array<double, 3>, std::uint32_t> seen;
    std::vector<std::uint32_t> target(mesh.positions.size());

    for (std::size_t i = 0; i < mesh.positions.size(); ++i) {
        const xmesh::geometry::Vec3& p = mesh.positions[i];
        std::array<double, 3> key = {p.x, p.y, p.z};

        if (tolerance > 0) {
            for (double& value: key)
                value = std::round(value / tolerance);
        }
        target[i] = seen.try_emplace(key, static_cast<std::uint32_t>(i)).first->second;
    }
    if (mesh.triangles.empty()) return;

    std::vector<bool> keep(mesh.triangles.size(), true);

    for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
        xmesh::mesh::Triangle& t = mesh.triangles[i];

        for (std::uint32_t& corner: t)
            corner = target[corner];
        keep[i] = t[0] != t[1] && t[1] != t[2] && t[0] != t[2];
    }
    xmesh::mesh::keep_triangles(mesh, keep); // drops the points no longer used
}

_nodiscard std::vector<std::uint32_t> xmesh::mesh::pieces(const xmesh::mesh::Mesh& mesh)
{
    std::vector<std::uint32_t> parent(mesh.positions.size());
    std::vector<std::uint32_t> result(mesh.triangles.size());
    std::unordered_map<std::uint32_t, std::uint32_t> names;

    std::iota(parent.begin(), parent.end(), 0u);

    // Union of the points of each triangle, with path halving
    const auto root = [&parent](std::uint32_t i) { // xstyle: ignore CPP-AUTO (lambda: its type cannot be written)
        while (parent[i] != i) {
            parent[i] = parent[parent[i]];
            i = parent[i];
        }
        return i;
    };

    for (const xmesh::mesh::Triangle& t: mesh.triangles) {
        parent[root(t[1])] = root(t[0]);
        parent[root(t[2])] = root(t[0]);
    }
    for (std::size_t i = 0; i < mesh.triangles.size(); ++i)
        result[i] = names.try_emplace(root(mesh.triangles[i][0]), static_cast<std::uint32_t>(names.size())).first->second;
    return result;
}

// Times each directed edge is used
static std::unordered_map<std::uint64_t, std::uint32_t> directed_edges(const xmesh::mesh::Mesh& mesh)
{
    std::unordered_map<std::uint64_t, std::uint32_t> edges;

    edges.reserve(mesh.triangles.size() * 3);
    for (const xmesh::mesh::Triangle& t: mesh.triangles) {
        for (std::size_t c = 0; c < 3; ++c)
            ++edges[edge_key(t[c], t[(c + 1) % 3])];
    }
    return edges;
}

_nodiscard std::vector<std::vector<std::uint32_t>> xmesh::mesh::boundary_loops(const xmesh::mesh::Mesh& mesh)
{
    const std::unordered_map<std::uint64_t, std::uint32_t> edges = directed_edges(mesh);
    std::multimap<std::uint32_t, std::uint32_t> next; // <from, to> of the edges without a neighbour
    std::vector<std::vector<std::uint32_t>> loops;

    // In the order of the triangles: the same loops every time
    for (const xmesh::mesh::Triangle& t: mesh.triangles) {
        for (std::size_t c = 0; c < 3; ++c)
            if (!edges.contains(edge_key(t[(c + 1) % 3], t[c]))) next.emplace(t[c], t[(c + 1) % 3]);
    }
    while (!next.empty()) {
        std::vector<std::uint32_t> loop = {next.begin()->first};
        std::uint32_t at = next.begin()->second;

        next.erase(next.begin());
        // Follows the border until it closes; an open chain (broken mesh) is not a loop
        while (at != loop.front()) {
            const std::multimap<std::uint32_t, std::uint32_t>::iterator step = next.find(at);

            if (step == next.end()) break;

            // Back on a point of the loop: the part after it is a loop of its own
            const std::vector<std::uint32_t>::iterator seen = std::find(loop.begin(), loop.end(), at);

            if (seen != loop.end()) {
                loops.emplace_back(seen, loop.end());
                loop.erase(seen, loop.end());
            }
            loop.push_back(at);
            at = step->second;
            next.erase(step);
        }
        if (at == loop.front() && loop.size() >= 3) loops.push_back(std::move(loop));
    }
    return loops;
}

_nodiscard xmesh::mesh::Health xmesh::mesh::inspect(const xmesh::mesh::Mesh& mesh)
{
    const std::unordered_map<std::uint64_t, std::uint32_t> edges = directed_edges(mesh);
    const std::vector<std::uint32_t> piece = xmesh::mesh::pieces(mesh);
    xmesh::mesh::Health health;

    health.triangles = mesh.triangles.size();
    health.pieces = piece.empty() ? 0 : *std::max_element(piece.begin(), piece.end()) + 1u;
    for (const auto &[key, uses]: edges) {
        const std::uint32_t from = static_cast<std::uint32_t>(key >> 32);
        const std::uint32_t to = static_cast<std::uint32_t>(key);
        const std::unordered_map<std::uint64_t, std::uint32_t>::const_iterator back = edges.find(edge_key(to, from));

        if (back == edges.end()) {
            if (uses == 1) ++health.boundary;
            else ++health.nonManifold;
        } else if (from < to && (uses > 1 || back->second > 1)) {
            ++health.nonManifold;
        }
    }
    return health;
}
