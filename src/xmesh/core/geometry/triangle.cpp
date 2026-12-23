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
##  @file triangle.cpp

File Description:
##  The seven regions around a triangle: its corners, its sides and its face
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/geometry/triangle.hpp"

_nodiscard xmesh::geometry::Vec3 xmesh::geometry::closest_on_triangle(const xmesh::geometry::Vec3& p, const xmesh::geometry::Vec3& a,
    const xmesh::geometry::Vec3& b, const xmesh::geometry::Vec3& c)
{
    const xmesh::geometry::Vec3 ab = b - a;
    const xmesh::geometry::Vec3 ac = c - a;
    const xmesh::geometry::Vec3 ap = p - a;
    const double d1 = dot(ab, ap);
    const double d2 = dot(ac, ap);

    if (d1 <= 0 && d2 <= 0) return a;

    const xmesh::geometry::Vec3 bp = p - b;
    const double d3 = dot(ab, bp);
    const double d4 = dot(ac, bp);

    if (d3 >= 0 && d4 <= d3) return b;

    const double vc = d1 * d4 - d3 * d2;

    if (vc <= 0 && d1 >= 0 && d3 <= 0) return a + ab * (d1 / (d1 - d3));

    const xmesh::geometry::Vec3 cp = p - c;
    const double d5 = dot(ab, cp);
    const double d6 = dot(ac, cp);

    if (d6 >= 0 && d5 <= d6) return c;

    const double vb = d5 * d2 - d1 * d6;

    if (vb <= 0 && d2 >= 0 && d6 <= 0) return a + ac * (d2 / (d2 - d6));

    const double va = d3 * d6 - d5 * d4;

    if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) return b + (c - b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));

    const double sum = va + vb + vc;

    // A triangle without area: one of its corners
    if (sum == 0) return a;
    return a + ab * (vb / sum) + ac * (vc / sum);
}
