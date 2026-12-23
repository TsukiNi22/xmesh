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
##  @file merge.cpp

File Description:
##  Trimmed iterative closest point between two meshes, and the addition of one to the other
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/geometry/PointTree.hpp"
#include "xmesh/core/geometry/triangle.hpp"
#include "xmesh/core/geometry/align.hpp"
#include "xmesh/core/mesh/merge.hpp"
#include <algorithm>
#include <utility>
#include <array>
#include <cmath>

// Share of the pairs, the closest ones, used to fit: the rest is what one pass saw and not the other
static constexpr double KEPT = 0.7;
// All as shares of the diagonal of the fixed mesh
static constexpr double SEARCH = 0.25;
static constexpr double CLOSE = 0.02;
static constexpr double CUT = 0.05;

// About `count` points, spread over the list
static std::vector<xmesh::geometry::Vec3> samples(const std::vector<xmesh::geometry::Vec3>& points, const std::size_t count)
{
    const std::size_t stride = std::max<std::size_t>(1, points.size() / count);
    std::vector<xmesh::geometry::Vec3> result;

    for (std::size_t i = 0; i < points.size(); i += stride)
        result.push_back(points[i]);
    return result;
}

static xmesh::geometry::Similarity refine(const std::vector<xmesh::geometry::Vec3>& points, const xmesh::geometry::PointTree& fixed,
    xmesh::geometry::Similarity current, const double diagonal, const bool with_scale, const std::size_t iterations)
{
    const double first = current.scale;
    double radius = diagonal * SEARCH;

    for (std::size_t n = 0; n < iterations; ++n) {
        std::vector<std::pair<double, std::pair<std::size_t, std::size_t>>> pairs; // <distance, <moving, fixed>>
        std::vector<xmesh::geometry::Vec3> from;
        std::vector<xmesh::geometry::Vec3> to;

        for (std::size_t i = 0; i < points.size(); ++i) {
            const std::optional<xmesh::geometry::Nearest> found = fixed.nearest(current.apply(points[i]), radius);

            if (found) pairs.push_back({found->distance, {i, found->index}});
        }
        if (pairs.size() < 3) break;
        std::sort(pairs.begin(), pairs.end());
        pairs.resize(std::max<std::size_t>(3, static_cast<std::size_t>(static_cast<double>(pairs.size()) * KEPT)));
        for (const auto &[_, pair]: pairs) {
            from.push_back(points[pair.first]);
            to.push_back(fixed.point(pair.second));
        }

        const std::optional<xmesh::geometry::Similarity> fit = xmesh::geometry::align(from, to, with_scale);

        // A scale running away: the fit collapses one pass on a corner of the other
        if (!fit || fit->scale < first * 0.5 || fit->scale > first * 2.0) break;
        // Without scale of its own the fit keeps 1, the scale of the start stays
        current = *fit;
        radius = std::max(diagonal * CLOSE, radius * 0.85);
    }
    return current;
}

// Mean squared distance, each one capped: low when most points are on the other mesh
static double cost(const std::vector<xmesh::geometry::Vec3>& points, const xmesh::geometry::PointTree& fixed,
    const xmesh::geometry::Similarity& similarity, const double diagonal)
{
    const double cap = diagonal * CUT;
    double sum = 0.0;

    for (const xmesh::geometry::Vec3& p: points) {
        const std::optional<xmesh::geometry::Nearest> found = fixed.nearest(similarity.apply(p), cap);
        const double distance = found ? found->distance : cap;

        sum += distance * distance;
    }
    return sum / static_cast<double>(points.size());
}

// The 24 rotations of a cube
static std::vector<xmesh::geometry::Mat3> quarter_turns(void)
{
    std::vector<xmesh::geometry::Mat3> result;
    std::array<std::size_t, 3> axes = {0, 1, 2};

    do {
        const bool even = (axes[0] + 1) % 3 == axes[1];

        for (std::size_t signs = 0; signs < 8; ++signs) {
            const std::array<double, 3> sign = {signs & 1 ? -1.0 : 1.0, signs & 2 ? -1.0 : 1.0, signs & 4 ? -1.0 : 1.0};

            // Determinant +1: a rotation, not a mirror
            if ((even ? 1.0 : -1.0) * sign[0] * sign[1] * sign[2] < 0) continue;

            xmesh::geometry::Mat3 turn;

            for (std::size_t row = 0; row < 3; ++row) {
                for (std::size_t column = 0; column < 3; ++column)
                    turn.m[row][column] = column == axes[row] ? sign[row] : 0.0;
            }
            result.push_back(turn);
        }
    } while (std::next_permutation(axes.begin(), axes.end()));
    return result;
}

static xmesh::geometry::Vec3 mean(const std::vector<xmesh::geometry::Vec3>& points)
{
    xmesh::geometry::Vec3 sum;

    for (const xmesh::geometry::Vec3& p: points)
        sum = sum + p;
    return sum * (1.0 / static_cast<double>(points.size()));
}

_nodiscard std::optional<xmesh::mesh::Alignment> xmesh::mesh::icp(const xmesh::mesh::Mesh& moving, const xmesh::mesh::Mesh& fixed,
    const std::optional<xmesh::geometry::Similarity>& start, const bool with_scale)
{
    if (moving.positions.size() < 3 || fixed.positions.size() < 3) return std::nullopt;

    const double diagonal = xmesh::mesh::bounds(fixed).size().length();
    const double other = xmesh::mesh::bounds(moving).size().length();

    if (diagonal <= 0 || other <= 0) return std::nullopt;

    const xmesh::geometry::PointTree tree(fixed.positions);
    const std::vector<xmesh::geometry::Vec3> few = samples(moving.positions, 500);
    const std::vector<xmesh::geometry::Vec3> many = samples(moving.positions, 3000);
    xmesh::geometry::Similarity best = start.value_or(xmesh::geometry::Similarity{});

    if (!start) {
        const double scale = with_scale ? diagonal / other : 1.0;
        const xmesh::geometry::Vec3 from = mean(moving.positions);
        const xmesh::geometry::Vec3 to = mean(fixed.positions);
        double lowest = -1.0;

        for (const xmesh::geometry::Mat3& turn: quarter_turns()) {
            const xmesh::geometry::Similarity guess{scale, turn, to - turn * from * scale};
            const xmesh::geometry::Similarity tried = refine(few, tree, guess, diagonal, with_scale, 15);
            const double value = cost(few, tree, tried, diagonal);

            if (lowest < 0 || value < lowest) {
                lowest = value;
                best = tried;
            }
        }
    }
    best = refine(many, tree, best, diagonal, with_scale, 60);

    std::vector<double> distances;
    std::size_t near = 0;

    for (const xmesh::geometry::Vec3& p: many) {
        const std::optional<xmesh::geometry::Nearest> found = tree.nearest(best.apply(p), diagonal * SEARCH);

        if (!found) continue;
        distances.push_back(found->distance);
        if (found->distance <= diagonal * CLOSE) ++near;
    }

    const double overlap = static_cast<double>(near) / static_cast<double>(many.size());

    if (distances.size() < 3 || overlap < 0.2) return std::nullopt;
    std::sort(distances.begin(), distances.end());
    distances.resize(std::max<std::size_t>(3, static_cast<std::size_t>(static_cast<double>(distances.size()) * KEPT)));

    double sum = 0.0;

    for (const double distance: distances)
        sum += distance * distance;

    const double rms = std::sqrt(sum / static_cast<double>(distances.size()));

    if (rms > diagonal * CLOSE) return std::nullopt;
    return xmesh::mesh::Alignment{best, rms, overlap};
}

std::size_t xmesh::mesh::merge_pass(xmesh::mesh::Mesh& target, const xmesh::mesh::Mesh& other, const double tolerance)
{
    if (target.positions.empty()) {
        target = other;
        return other.triangles.empty() ? other.positions.size() : other.triangles.size();
    }

    const xmesh::geometry::PointTree tree(target.positions);
    std::vector<std::vector<std::uint32_t>> around(target.positions.size());

    for (std::size_t i = 0; i < target.triangles.size(); ++i) {
        for (const std::uint32_t point: target.triangles[i])
            around[point].push_back(static_cast<std::uint32_t>(i));
    }

    // Distance to the triangles of the nearest point: a large flat triangle has no point close to its middle
    const auto covered = [&](const xmesh::geometry::Vec3& p) { // xstyle: ignore CPP-AUTO (lambda: its type cannot be written)
        const std::optional<xmesh::geometry::Nearest> found = tree.nearest(p);

        if (!found) return false;
        if (found->distance <= tolerance) return true;
        for (const std::uint32_t i: around[found->index]) {
            const xmesh::mesh::Triangle& t = target.triangles[i];

            if ((p - closest_on_triangle(p, target.positions[t[0]], target.positions[t[1]], target.positions[t[2]])).length() <= tolerance) return true;
        }
        return false;
    };
    xmesh::mesh::Mesh added = other;

    // Textures of both passes keep a file name of their own
    for (xmesh::mesh::Texture& texture: added.textures) {
        const auto taken = [&target](const std::string& name) { // xstyle: ignore CPP-AUTO (lambda: its type cannot be written)
            return std::any_of(target.textures.begin(), target.textures.end(), [&name](const xmesh::mesh::Texture& t) {return t.name == name;});
        };

        while (taken(texture.name)) texture.name = "pass_" + texture.name;
    }
    if (!added.triangles.empty()) {
        std::vector<bool> keep(added.triangles.size());

        for (std::size_t i = 0; i < added.triangles.size(); ++i) {
            const xmesh::mesh::Triangle& t = added.triangles[i];

            keep[i] = !covered(added.positions[t[0]]) && !covered(added.positions[t[1]]) && !covered(added.positions[t[2]]);
        }
        xmesh::mesh::keep_triangles(added, keep);
    } else {
        const bool colored = added.colored();
        std::size_t out = 0;

        for (std::size_t i = 0; i < added.positions.size(); ++i) {
            if (covered(added.positions[i])) continue;
            added.positions[out] = added.positions[i];
            if (colored) added.colors[out] = added.colors[i];
            ++out;
        }
        added.positions.resize(out);
        if (colored) added.colors.resize(out);
    }

    const std::size_t count = added.triangles.empty() ? added.positions.size() : added.triangles.size();

    if (count > 0) xmesh::mesh::append(target, added);
    return count;
}
