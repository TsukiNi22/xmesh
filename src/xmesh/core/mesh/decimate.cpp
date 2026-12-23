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
##  @file decimate.cpp

File Description:
##  Collapse of the cheapest edge first (Garland and Heckbert), one end moved onto the other
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/mesh/topology.hpp"
#include "xmesh/core/mesh/decimate.hpp"
#include <unordered_set>
#include <algorithm>
#include <array>
#include <tuple>
#include <queue>

// Weight of the planes which hold an open border in place
static constexpr double BORDER_WEIGHT = 10.0;
// A collapse turning a triangle further than this (cosine) is refused
static constexpr double LEAST_TURN = 0.2;

// Sum of squared distances to a set of planes, the upper half of a symmetric 4x4 matrix
struct Quadric {
    std::array<double, 10> q{};

    void plane(const xmesh::geometry::Vec3& n, const double d, const double weight)
    {
        const std::array<double, 10> add = {n.x * n.x, n.x * n.y, n.x * n.z, n.x * d, n.y * n.y, n.y * n.z, n.y * d, n.z * n.z, n.z * d, d * d};

        for (std::size_t i = 0; i < add.size(); ++i)
            this->q[i] += add[i] * weight;
    }

    void add(const Quadric& other)
    {
        for (std::size_t i = 0; i < this->q.size(); ++i)
            this->q[i] += other.q[i];
    }

    double at(const xmesh::geometry::Vec3& p) const
    {
        return p.x * (this->q[0] * p.x + 2 * this->q[1] * p.y + 2 * this->q[2] * p.z + 2 * this->q[3])
            + p.y * (this->q[4] * p.y + 2 * this->q[5] * p.z + 2 * this->q[6])
            + p.z * (this->q[7] * p.z + 2 * this->q[8]) + this->q[9];
    }
};

// <cost, point removed, point kept, stamp of each>: a stamp out of date means a candidate out of date
using Candidate = std::tuple<double, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t>;

struct Net {
    xmesh::mesh::Mesh& mesh;
    std::vector<std::vector<std::uint32_t>> around; // triangles of each point
    std::vector<bool> alive; // per triangle
    std::vector<bool> border; // per point
    std::vector<Quadric> quadrics;
    std::vector<std::uint32_t> stamps;
    std::priority_queue<Candidate, std::vector<Candidate>, std::greater<Candidate>> queue;
    std::size_t faces = 0;
};

static std::size_t corner_of(const xmesh::mesh::Triangle& t, const std::uint32_t point)
{
    return t[0] == point ? 0 : (t[1] == point ? 1 : 2);
}

static bool holds(const xmesh::mesh::Triangle& t, const std::uint32_t point)
{
    return t[0] == point || t[1] == point || t[2] == point;
}

static void propose(Net& net, const std::uint32_t from, const std::uint32_t onto)
{
    Quadric sum = net.quadrics[from];

    sum.add(net.quadrics[onto]);
    net.queue.emplace(sum.at(net.mesh.positions[onto]), from, onto, net.stamps[from], net.stamps[onto]);
}

static std::vector<std::uint32_t> neighbours(const Net& net, const std::uint32_t point)
{
    std::vector<std::uint32_t> result;

    for (const std::uint32_t i: net.around[point]) {
        if (!net.alive[i]) continue;
        for (const std::uint32_t other: net.mesh.triangles[i])
            if (other != point) result.push_back(other);
    }
    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

static xmesh::geometry::Vec3 facing(const xmesh::mesh::Mesh& mesh, const xmesh::mesh::Triangle& t)
{
    return cross(mesh.positions[t[1]] - mesh.positions[t[0]], mesh.positions[t[2]] - mesh.positions[t[0]]);
}

// The collapse must keep the surface as it is: same borders, no fold, no triangle twice
static bool allowed(const Net& net, const std::uint32_t from, const std::uint32_t onto, const std::vector<std::uint32_t>& shared,
    const std::vector<std::uint32_t>& moved)
{
    if (shared.empty() || shared.size() > 2) return false;
    if (net.border[from] && (shared.size() != 1 || !net.border[onto])) return false;

    const std::vector<std::uint32_t> first = neighbours(net, from);
    const std::vector<std::uint32_t> second = neighbours(net, onto);
    std::vector<std::uint32_t> both;

    // The ends share the third points of the triangles of the edge, and nothing else
    std::set_intersection(first.begin(), first.end(), second.begin(), second.end(), std::back_inserter(both));
    if (both.size() != shared.size()) return false;

    for (const std::uint32_t i: moved) {
        xmesh::mesh::Triangle after = net.mesh.triangles[i];

        after[corner_of(after, from)] = onto;

        const xmesh::geometry::Vec3 old = facing(net.mesh, net.mesh.triangles[i]);
        const xmesh::geometry::Vec3 now = facing(net.mesh, after);

        if (now.length() == 0 || dot(normalized(old), normalized(now)) < LEAST_TURN) return false;
        for (const std::uint32_t j: net.around[onto]) {
            const xmesh::mesh::Triangle& t = net.mesh.triangles[j];

            if (net.alive[j] && !holds(t, from) && holds(t, after[0]) && holds(t, after[1]) && holds(t, after[2])) return false;
        }
    }
    return true;
}

// Texture coordinates of the moved corners, taken from the triangle of the edge on the same side of a seam.
// false: a triangle has no such neighbour, the collapse would tear the texture
static bool seam_uvs(const Net& net, const std::uint32_t from, const std::uint32_t onto, const std::vector<std::uint32_t>& shared,
    const std::vector<std::uint32_t>& moved, std::vector<xmesh::mesh::Uv>& result)
{
    const xmesh::mesh::Mesh& mesh = net.mesh;
    const auto uv = [&mesh](const std::uint32_t triangle, const std::uint32_t point) { // xstyle: ignore CPP-AUTO (lambda: its type cannot be written)
        return mesh.uvs[triangle * 3 + corner_of(mesh.triangles[triangle], point)];
    };
    const auto material = [&mesh](const std::uint32_t triangle) { // xstyle: ignore CPP-AUTO (lambda: its type cannot be written)
        return mesh.materials.empty() ? 0u : mesh.materials[triangle];
    };

    for (const std::uint32_t i: moved) {
        bool found = false;
        xmesh::mesh::Uv target{};

        for (const std::uint32_t side: shared) {
            if (material(side) != material(i) || uv(side, from) != uv(i, from)) continue;
            if (found && uv(side, onto) != target) return false;
            target = uv(side, onto);
            found = true;
        }
        if (!found) return false;
        result.push_back(target);
    }
    return true;
}

static void collapse(Net& net, const std::uint32_t from, const std::uint32_t onto)
{
    std::vector<std::uint32_t> shared;
    std::vector<std::uint32_t> moved;

    for (const std::uint32_t i: net.around[from]) {
        if (!net.alive[i]) continue;
        if (holds(net.mesh.triangles[i], onto)) shared.push_back(i);
        else moved.push_back(i);
    }
    if (!allowed(net, from, onto, shared, moved)) return;

    const bool textured = net.mesh.textured();
    std::vector<xmesh::mesh::Uv> uvs;

    if (textured && !seam_uvs(net, from, onto, shared, moved, uvs)) return;

    for (const std::uint32_t i: shared)
        net.alive[i] = false;
    net.faces -= shared.size();
    for (std::size_t n = 0; n < moved.size(); ++n) {
        xmesh::mesh::Triangle& t = net.mesh.triangles[moved[n]];
        const std::size_t corner = corner_of(t, from);

        t[corner] = onto;
        if (textured) net.mesh.uvs[moved[n] * 3 + corner] = uvs[n];
        net.around[onto].push_back(moved[n]);
    }
    std::erase_if(net.around[onto], [&net](const std::uint32_t i) {return !net.alive[i];});
    net.around[from].clear();
    net.quadrics[onto].add(net.quadrics[from]);
    ++net.stamps[from];
    ++net.stamps[onto];
    for (const std::uint32_t other: neighbours(net, onto)) {
        propose(net, onto, other);
        propose(net, other, onto);
    }
}

// Planes of the triangles around each point, weighted by their area, and walls along the open borders
static void prepare(Net& net)
{
    std::unordered_set<std::uint64_t> edges;
    const auto key = [](const std::uint32_t a, const std::uint32_t b) {return (static_cast<std::uint64_t>(a) << 32) | b;}; // xstyle: ignore CPP-AUTO (lambda: its type cannot be written)

    for (const xmesh::mesh::Triangle& t: net.mesh.triangles) {
        for (std::size_t c = 0; c < 3; ++c)
            edges.insert(key(t[c], t[(c + 1) % 3]));
    }
    for (std::size_t i = 0; i < net.mesh.triangles.size(); ++i) {
        const xmesh::mesh::Triangle& t = net.mesh.triangles[i];
        const xmesh::geometry::Vec3 cross_ = facing(net.mesh, t);
        const xmesh::geometry::Vec3 normal = normalized(cross_);
        const double area = cross_.length() * 0.5;

        for (std::size_t c = 0; c < 3; ++c) {
            const std::uint32_t a = t[c];
            const std::uint32_t b = t[(c + 1) % 3];

            net.around[a].push_back(static_cast<std::uint32_t>(i));
            net.quadrics[a].plane(normal, -dot(normal, net.mesh.positions[a]), area);
            if (edges.contains(key(b, a))) continue;

            const xmesh::geometry::Vec3 edge = net.mesh.positions[b] - net.mesh.positions[a];
            const xmesh::geometry::Vec3 wall = normalized(cross(edge, normal));
            const double offset = -dot(wall, net.mesh.positions[a]);

            net.border[a] = true;
            net.border[b] = true;
            net.quadrics[a].plane(wall, offset, dot(edge, edge) * BORDER_WEIGHT);
            net.quadrics[b].plane(wall, offset, dot(edge, edge) * BORDER_WEIGHT);
        }
    }
}

void xmesh::mesh::decimate(xmesh::mesh::Mesh& mesh, const std::size_t triangles)
{
    xmesh::mesh::weld(mesh);
    if (mesh.triangles.size() <= triangles) return;

    Net net{mesh, {}, {}, {}, {}, {}, {}, mesh.triangles.size()};

    net.around.resize(mesh.positions.size());
    net.alive.assign(mesh.triangles.size(), true);
    net.border.assign(mesh.positions.size(), false);
    net.quadrics.resize(mesh.positions.size());
    net.stamps.assign(mesh.positions.size(), 0);
    prepare(net);
    for (std::uint32_t i = 0; i < mesh.positions.size(); ++i) {
        for (const std::uint32_t other: neighbours(net, i))
            propose(net, i, other);
    }
    while (net.faces > triangles && !net.queue.empty()) {
        const auto [cost, from, onto, fromStamp, ontoStamp] = net.queue.top();

        net.queue.pop();
        if (net.stamps[from] != fromStamp || net.stamps[onto] != ontoStamp) continue;
        collapse(net, from, onto);
    }
    xmesh::mesh::keep_triangles(mesh, net.alive);
}
