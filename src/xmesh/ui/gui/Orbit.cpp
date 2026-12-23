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
##  @file Orbit.cpp

File Description:
##  Math of the orbit camera
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/ui/gui/Orbit.hpp"
#include <algorithm>
#include <numbers>
#include <cmath>

static constexpr double FOV = std::numbers::pi / 4;
static constexpr double PITCH_LIMIT = 1.55; // never over the pole: the up of the camera stays defined
static constexpr double TURN_SPEED = 0.008; // radians per pixel

_nodiscard std::array<xmesh::geometry::Vec3, 3> xmesh::ui::Orbit::axes_(void) const
{
    const xmesh::geometry::Vec3 back = {std::cos(this->_pitch) * std::sin(this->_yaw), std::sin(this->_pitch),
        std::cos(this->_pitch) * std::cos(this->_yaw)};
    const xmesh::geometry::Vec3 right = normalized(cross(xmesh::geometry::Vec3{0, 1, 0}, back));

    return {right, cross(back, right), back};
}

void xmesh::ui::Orbit::turn(const double dx, const double dy)
{
    this->_yaw -= dx * TURN_SPEED;
    this->_pitch = std::clamp(this->_pitch + dy * TURN_SPEED, -PITCH_LIMIT, PITCH_LIMIT);
}

void xmesh::ui::Orbit::pan(const double dx, const double dy, const double height)
{
    const auto [right, up, back] = this->axes_();
    const double unit = 2 * this->_distance * std::tan(FOV / 2) / std::max(height, 1.0);

    this->_target = this->_target + right * (-dx * unit) + up * (dy * unit);
}

void xmesh::ui::Orbit::fit(const xmesh::mesh::Bounds& bounds)
{
    const double radius = bounds.size().length() / 2;

    this->_radius = radius > 0 ? radius : 1.0;
    this->_target = bounds.centre();
    this->_distance = this->_radius / std::sin(FOV / 2);
}

_nodiscard xmesh::ui::Matrix xmesh::ui::Orbit::camera(void) const
{
    const auto [right, up, back] = this->axes_();
    const xmesh::geometry::Vec3 eye = this->eye();
    const std::array<double, 16> values = {
        right.x, up.x, back.x, 0,
        right.y, up.y, back.y, 0,
        right.z, up.z, back.z, 0,
        -dot(right, eye), -dot(up, eye), -dot(back, eye), 1,
    };
    xmesh::ui::Matrix matrix = {};

    for (std::size_t i = 0; i < values.size(); ++i)
        matrix[i] = static_cast<float>(values[i]);
    return matrix;
}

_nodiscard xmesh::ui::Matrix xmesh::ui::Orbit::projection(const double width, const double height) const
{
    const double near = this->_radius / 500;
    const double far = this->_distance + this->_radius * 4;
    const double f = 1 / std::tan(FOV / 2);
    const double ratio = width > 0 && height > 0 ? width / height : 1.0;

    return {
        static_cast<float>(f / ratio), 0, 0, 0,
        0, static_cast<float>(f), 0, 0,
        0, 0, static_cast<float>((far + near) / (near - far)), -1,
        0, 0, static_cast<float>((2 * far * near) / (near - far)), 0,
    };
}

_nodiscard xmesh::geometry::Vec3 xmesh::ui::Orbit::ray(const xmesh::ui::Pixel& pixel, const double width, const double height) const
{
    const auto [right, up, back] = this->axes_();
    const double f = height / 2 / std::tan(FOV / 2);

    return normalized(right * ((pixel.first - width / 2) / f) + up * ((height / 2 - pixel.second) / f) - back);
}

_nodiscard std::optional<xmesh::ui::Pixel> xmesh::ui::Orbit::project(const xmesh::geometry::Vec3& point, const double width, const double height) const
{
    const auto [right, up, back] = this->axes_();
    const xmesh::geometry::Vec3 local = point - this->eye();
    const double depth = -dot(local, back);

    if (depth <= 0) return std::nullopt;

    const double f = height / 2 / std::tan(FOV / 2);

    return xmesh::ui::Pixel{width / 2 + dot(local, right) * f / depth, height / 2 - dot(local, up) * f / depth};
}
