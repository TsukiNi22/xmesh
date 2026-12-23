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
##  @file splat.cpp

File Description:
##  Gaussian splats moved, written and turned into points
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/export/splat.hpp"
#include "x/app/paths/files.hpp"
#include "x/app/text.hpp"
#include <algorithm>
#include <cstring>
#include <cmath>

// Millions of splats are far larger than the default limit of x::app::read_file
static constexpr std::size_t LIMIT = std::size_t{2} * 1024 * 1024 * 1024;
// Under this opacity a splat is haze, not a surface
static constexpr double SHOWN = 0.3;

// The rotation `a` after `b`
static std::array<double, 4> product(const std::array<double, 4>& a, const std::array<double, 4>& b)
{
    return {
        a[0] * b[0] - a[1] * b[1] - a[2] * b[2] - a[3] * b[3],
        a[0] * b[1] + a[1] * b[0] + a[2] * b[3] - a[3] * b[2],
        a[0] * b[2] - a[1] * b[3] + a[2] * b[0] + a[3] * b[1],
        a[0] * b[3] + a[1] * b[2] - a[2] * b[1] + a[3] * b[0],
    };
}

static std::uint8_t byte(const double value)
{
    return static_cast<std::uint8_t>(std::clamp(std::round(value), 0.0, 255.0));
}

static void append(std::string& out, const double value)
{
    const float narrow = static_cast<float>(value);

    out.append(reinterpret_cast<const char*>(&narrow), sizeof(narrow));
}

_nodiscard std::vector<xmesh::io::Splat> xmesh::io::load_splats(const std::filesystem::path& file)
{
    const std::optional<std::string> data = x::app::read_file(file, LIMIT);

    if (!data) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "not read: " + file.string());
    return xmesh::io::read_splat_ply(*data);
}

void xmesh::io::move_splats(std::vector<xmesh::io::Splat>& splats, const xmesh::geometry::Similarity& similarity)
{
    const std::array<double, 4> turn = to_quaternion(similarity.rotation);

    for (xmesh::io::Splat& splat: splats) {
        splat.position = similarity.apply(splat.position);
        for (double& size: splat.scale) size *= similarity.scale;
        splat.rotation = product(turn, splat.rotation);
    }
}

_nodiscard std::string xmesh::io::write_splat(const std::vector<xmesh::io::Splat>& splats)
{
    // <weight, index>: a viewer loading the file shows the large and opaque ones first
    std::vector<std::pair<double, std::size_t>> order(splats.size());
    std::string out;

    for (std::size_t i = 0; i < splats.size(); ++i)
        order[i] = {splats[i].opacity * splats[i].scale[0] * splats[i].scale[1] * splats[i].scale[2], i};
    std::stable_sort(order.begin(), order.end(), [](const std::pair<double, std::size_t>& a, const std::pair<double, std::size_t>& b) {return a.first > b.first;});
    out.reserve(splats.size() * 32);
    for (const auto &[_, i]: order) {
        const xmesh::io::Splat& splat = splats[i];

        for (int axis = 0; axis < 3; ++axis) append(out, splat.position.at(axis));
        for (const double size: splat.scale) append(out, size);
        for (const double channel: splat.color) out.push_back(static_cast<char>(byte(channel * 255.0)));
        out.push_back(static_cast<char>(byte(splat.opacity * 255.0)));
        for (const double part: splat.rotation) out.push_back(static_cast<char>(byte(part * 128.0 + 128.0)));
    }
    return out;
}

_nodiscard std::string xmesh::io::write_splat_ply(const std::vector<xmesh::io::Splat>& splats)
{
    std::string out = "ply\nformat binary_little_endian 1.0\ncomment xmesh splats\nelement vertex " + std::to_string(splats.size()) + "\n";

    for (const char* name: {"x", "y", "z", "f_dc_0", "f_dc_1", "f_dc_2", "opacity", "scale_0", "scale_1", "scale_2", "rot_0", "rot_1", "rot_2", "rot_3"})
        out += std::string("property float ") + name + "\n";
    out += "end_header\n";
    out.reserve(out.size() + splats.size() * 14 * sizeof(float));
    for (const xmesh::io::Splat& splat: splats) {
        const double opacity = std::clamp(splat.opacity, 1e-6, 1.0 - 1e-6);

        for (int axis = 0; axis < 3; ++axis) append(out, splat.position.at(axis));
        for (const double channel: splat.color) append(out, (channel - 0.5) / xmesh::io::HARMONIC);
        append(out, std::log(opacity / (1.0 - opacity)));
        for (const double size: splat.scale) append(out, std::log(std::max(size, 1e-12)));
        for (const double part: splat.rotation) append(out, part);
    }
    return out;
}

void xmesh::io::save_splats(const std::vector<xmesh::io::Splat>& splats, const std::filesystem::path& file, const bool replace)
{
    const std::string extension = x::app::lower(file.extension().string());

    if (extension != ".splat" && extension != ".ply")
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "splats export to .splat or .ply: " + file.string());
    if (!replace && std::filesystem::exists(file))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "the file exists: " + file.string());
    x::app::write_file(file, extension == ".splat" ? xmesh::io::write_splat(splats) : xmesh::io::write_splat_ply(splats), x::app::Access::Shared);
}

_nodiscard xmesh::mesh::Mesh xmesh::io::splat_points(const std::vector<xmesh::io::Splat>& splats, const bool scaled)
{
    xmesh::mesh::Mesh cloud;

    cloud.scaled = scaled;
    for (const xmesh::io::Splat& splat: splats) {
        if (splat.opacity < SHOWN) continue;
        cloud.positions.push_back(splat.position);
        cloud.colors.push_back({byte(splat.color[0] * 255.0), byte(splat.color[1] * 255.0), byte(splat.color[2] * 255.0)});
    }
    return cloud;
}
