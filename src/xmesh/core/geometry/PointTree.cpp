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
##  @file PointTree.cpp

File Description:
##  Build and query of the k-d tree
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/geometry/PointTree.hpp"
#include <algorithm>
#include <numeric>
#include <cmath>

xmesh::geometry::PointTree::PointTree(std::vector<xmesh::geometry::Vec3> points)
: _points{std::move(points)}, _order(_points.size())
{
    std::iota(this->_order.begin(), this->_order.end(), 0u);
    this->build_(0, this->_order.size(), 0);
}

void xmesh::geometry::PointTree::build_(const std::size_t first, const std::size_t last, const int axis)
{
    if (last - first < 2) return;

    const std::size_t middle = first + (last - first) / 2;

    std::nth_element(this->_order.begin() + static_cast<std::ptrdiff_t>(first), this->_order.begin() + static_cast<std::ptrdiff_t>(middle),
        this->_order.begin() + static_cast<std::ptrdiff_t>(last),
        [this, axis](const std::uint32_t a, const std::uint32_t b) {return this->_points[a].at(axis) < this->_points[b].at(axis);});
    this->build_(first, middle, (axis + 1) % 3);
    this->build_(middle + 1, last, (axis + 1) % 3);
}

void xmesh::geometry::PointTree::search_(const xmesh::geometry::Vec3& p, const std::size_t first, const std::size_t last,
    const int axis, double& best, std::size_t& found) const
{
    if (first >= last) return;

    const std::size_t middle = first + (last - first) / 2;
    const std::uint32_t index = this->_order[middle];
    const xmesh::geometry::Vec3 offset = p - this->_points[index];
    const double squared = dot(offset, offset);

    if (squared < best) {
        best = squared;
        found = index;
    }

    const double across = offset.at(axis);
    const int next = (axis + 1) % 3;

    // The side of the point first: the other one only when the split is closer than the best so far
    if (across < 0) {
        this->search_(p, first, middle, next, best, found);
        if (across * across < best) this->search_(p, middle + 1, last, next, best, found);
    } else {
        this->search_(p, middle + 1, last, next, best, found);
        if (across * across < best) this->search_(p, first, middle, next, best, found);
    }
}

_nodiscard std::optional<xmesh::geometry::Nearest> xmesh::geometry::PointTree::nearest(const xmesh::geometry::Vec3& p,
    const double radius) const
{
    double best = radius * radius;
    std::size_t found = this->_points.size();

    this->search_(p, 0, this->_order.size(), 0, best, found);
    if (found == this->_points.size()) return std::nullopt;
    return xmesh::geometry::Nearest{found, std::sqrt(best)};
}
