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
##  @file pick.cpp

File Description:
##  Ray against the triangles (Moller Trumbore), or against the points of a cloud
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/mesh/pick.hpp"
#include <limits>
#include <cmath>

// Angle under which a point of a cloud counts as clicked
static constexpr double POINT_REACH = 0.02;

// Distance along the unit ray, nullopt: missed or behind
static std::optional<double> hit(const xmesh::geometry::Vec3& origin, const xmesh::geometry::Vec3& ray,
    const xmesh::geometry::Vec3& a, const xmesh::geometry::Vec3& b, const xmesh::geometry::Vec3& c)
{
    const xmesh::geometry::Vec3 first = b - a;
    const xmesh::geometry::Vec3 second = c - a;
    const xmesh::geometry::Vec3 h = cross(ray, second);
    const double det = dot(first, h);

    if (det == 0.0) return std::nullopt;

    const xmesh::geometry::Vec3 s = origin - a;
    const double u = dot(s, h) / det;

    if (u < 0.0 || u > 1.0) return std::nullopt;

    const xmesh::geometry::Vec3 q = cross(s, first);
    const double v = dot(ray, q) / det;

    if (v < 0.0 || u + v > 1.0) return std::nullopt;

    const double distance = dot(second, q) / det;

    if (distance <= 0.0) return std::nullopt;
    return distance;
}

_nodiscard std::optional<xmesh::geometry::Vec3> xmesh::mesh::pick(const xmesh::mesh::Mesh& mesh,
    const xmesh::geometry::Vec3& origin, const xmesh::geometry::Vec3& direction)
{
    const xmesh::geometry::Vec3 ray = normalized(direction);
    std::optional<xmesh::geometry::Vec3> found;

    if (mesh.triangles.empty()) {
        double aside = POINT_REACH;

        for (const xmesh::geometry::Vec3& point: mesh.positions) {
            const xmesh::geometry::Vec3 to = point - origin;
            const double along = dot(to, ray);

            if (along <= 0.0) continue;

            const double gap = (to - ray * along).length() / along;

            if (gap < aside) {
                aside = gap;
                found = point;
            }
        }
        return found;
    }

    double nearest = std::numeric_limits<double>::infinity();

    for (const xmesh::mesh::Triangle& triangle: mesh.triangles) {
        const std::optional<double> distance = hit(origin, ray, mesh.positions[triangle[0]], mesh.positions[triangle[1]], mesh.positions[triangle[2]]);

        if (!distance || *distance >= nearest) continue;
        nearest = *distance;
        found = origin + ray * nearest;
    }
    return found;
}
