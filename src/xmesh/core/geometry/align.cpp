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
##  @file align.cpp

File Description:
##  Horn's quaternion method and a seeded RANSAC plane
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/geometry/align.hpp"
#include <algorithm>
#include <random>

// Eigenvector of the largest eigenvalue of a symmetric 4x4 matrix (Jacobi rotations)
static std::array<double, 4> largest_eigenvector(std::array<std::array<double, 4>, 4> a)
{
    std::array<std::array<double, 4>, 4> v = {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}}};

    for (int sweep = 0; sweep < 60; ++sweep) {
        for (std::size_t p = 0; p < 3; ++p) {
            for (std::size_t q = p + 1; q < 4; ++q) {
                if (std::abs(a[p][q]) < 1e-15) continue;
                const double theta = (a[q][q] - a[p][p]) / (2.0 * a[p][q]);
                const double t = (theta >= 0 ? 1.0 : -1.0) / (std::abs(theta) + std::sqrt(theta * theta + 1.0));
                const double c = 1.0 / std::sqrt(t * t + 1.0);
                const double s = t * c;

                for (std::size_t k = 0; k < 4; ++k) {
                    const double kp = a[k][p];
                    const double kq = a[k][q];

                    a[k][p] = c * kp - s * kq;
                    a[k][q] = s * kp + c * kq;
                }
                for (std::size_t k = 0; k < 4; ++k) {
                    const double pk = a[p][k];
                    const double qk = a[q][k];
                    const double vp = v[k][p];
                    const double vq = v[k][q];

                    a[p][k] = c * pk - s * qk;
                    a[q][k] = s * pk + c * qk;
                    v[k][p] = c * vp - s * vq;
                    v[k][q] = s * vp + c * vq;
                }
            }
        }
    }

    std::size_t best = 0;

    for (std::size_t i = 1; i < 4; ++i)
        if (a[i][i] > a[best][best]) best = i;
    return {v[0][best], v[1][best], v[2][best], v[3][best]};
}

_nodiscard std::optional<xmesh::geometry::Similarity> xmesh::geometry::align(std::span<const xmesh::geometry::Vec3> from,
    std::span<const xmesh::geometry::Vec3> to, const bool with_scale)
{
    if (from.size() != to.size() || from.size() < 3) return std::nullopt;

    xmesh::geometry::Vec3 centreFrom;
    xmesh::geometry::Vec3 centreTo;
    const double count = static_cast<double>(from.size());

    for (std::size_t i = 0; i < from.size(); ++i) {
        centreFrom = centreFrom + from[i] * (1.0 / count);
        centreTo = centreTo + to[i] * (1.0 / count);
    }

    std::array<std::array<double, 3>, 3> s = {};
    double spreadFrom = 0.0;
    double spreadTo = 0.0;

    for (std::size_t i = 0; i < from.size(); ++i) {
        const xmesh::geometry::Vec3 a = from[i] - centreFrom;
        const xmesh::geometry::Vec3 b = to[i] - centreTo;

        spreadFrom += dot(a, a);
        spreadTo += dot(b, b);
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c)
                s[r][c] += a.at(r) * b.at(c);
        }
    }
    if (spreadFrom < 1e-18 || spreadTo < 1e-18) return std::nullopt;

    const std::array<std::array<double, 4>, 4> n = {{
        {s[0][0] + s[1][1] + s[2][2], s[1][2] - s[2][1], s[2][0] - s[0][2], s[0][1] - s[1][0]},
        {s[1][2] - s[2][1], s[0][0] - s[1][1] - s[2][2], s[0][1] + s[1][0], s[2][0] + s[0][2]},
        {s[2][0] - s[0][2], s[0][1] + s[1][0], -s[0][0] + s[1][1] - s[2][2], s[1][2] + s[2][1]},
        {s[0][1] - s[1][0], s[2][0] + s[0][2], s[1][2] + s[2][1], -s[0][0] - s[1][1] + s[2][2]},
    }};
    const std::array<double, 4> q = largest_eigenvector(n);
    xmesh::geometry::Similarity result;

    result.rotation = from_quaternion(q[0], q[1], q[2], q[3]);
    // Symmetric estimate of the scale: the same error on both sides
    result.scale = with_scale ? std::sqrt(spreadTo / spreadFrom) : 1.0;
    result.translation = centreTo - result.rotation * centreFrom * result.scale;
    return result;
}

_nodiscard std::optional<xmesh::geometry::Plane> xmesh::geometry::fit_plane(std::span<const xmesh::geometry::Vec3> points,
    const double tolerance, const std::size_t iterations, const std::uint32_t seed)
{
    if (points.size() < 3) return std::nullopt;

    std::mt19937 random(seed);
    std::uniform_int_distribution<std::size_t> pick(0, points.size() - 1);
    // A sample of a large cloud is enough to rank the planes
    const std::size_t stride = std::max<std::size_t>(1, points.size() / 20000);
    std::optional<xmesh::geometry::Plane> best;
    std::size_t bestCount = 0;

    for (std::size_t i = 0; i < iterations; ++i) {
        const xmesh::geometry::Vec3 a = points[pick(random)];
        const xmesh::geometry::Vec3 b = points[pick(random)];
        const xmesh::geometry::Vec3 c = points[pick(random)];
        const xmesh::geometry::Vec3 normal = cross(b - a, c - a);

        if (normal.length() < 1e-12) continue;

        const xmesh::geometry::Plane plane = {normalized(normal), dot(normalized(normal), a)};
        std::size_t count = 0;

        for (std::size_t k = 0; k < points.size(); k += stride)
            if (std::abs(plane.distance(points[k])) <= tolerance) ++count;
        if (count > bestCount) {
            bestCount = count;
            best = plane;
        }
    }
    return best;
}
