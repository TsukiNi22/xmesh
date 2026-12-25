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
##  @file Mesh.cpp

File Description:
##  Checks, bounds and edits shared by every mesh tool
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/mesh/Mesh.hpp"
#include <algorithm>

void xmesh::mesh::check_mesh(const xmesh::mesh::Mesh& mesh)
{
    const std::size_t count = mesh.positions.size();

    for (const xmesh::mesh::Triangle& t: mesh.triangles) {
        if (t[0] >= count || t[1] >= count || t[2] >= count)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Codec, "triangle of a missing point");
    }
    if (!mesh.colors.empty() && mesh.colors.size() != count) throw utils::exception::ErrorException(utils::exception::InternalCode::Codec, "colours");
    if (!mesh.uvs.empty() && mesh.uvs.size() != mesh.triangles.size() * 3) throw utils::exception::ErrorException(utils::exception::InternalCode::Codec, "texture coordinates");
    if (!mesh.materials.empty() && mesh.materials.size() != mesh.triangles.size()) throw utils::exception::ErrorException(utils::exception::InternalCode::Codec, "materials");
    for (const std::uint32_t material: mesh.materials)
        if (material >= std::max<std::size_t>(mesh.textures.size(), 1)) throw utils::exception::ErrorException(utils::exception::InternalCode::Codec, "material out of range");
    for (const xmesh::geometry::Vec3& p: mesh.positions)
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) throw utils::exception::ErrorException(utils::exception::InternalCode::Codec, "a point is not a number");
}

_nodiscard xmesh::mesh::Bounds xmesh::mesh::bounds(const xmesh::mesh::Mesh& mesh)
{
    if (mesh.positions.empty()) return {};

    xmesh::mesh::Bounds result = {mesh.positions.front(), mesh.positions.front()};

    for (const xmesh::geometry::Vec3& p: mesh.positions) {
        result.low = {std::min(result.low.x, p.x), std::min(result.low.y, p.y), std::min(result.low.z, p.z)};
        result.high = {std::max(result.high.x, p.x), std::max(result.high.y, p.y), std::max(result.high.z, p.z)};
    }
    return result;
}

void xmesh::mesh::transform(xmesh::mesh::Mesh& mesh, const xmesh::geometry::Similarity& similarity)
{
    for (xmesh::geometry::Vec3& p: mesh.positions)
        p = similarity.apply(p);
}

_nodiscard std::vector<xmesh::geometry::Vec3> xmesh::mesh::vertex_normals(const xmesh::mesh::Mesh& mesh)
{
    std::vector<xmesh::geometry::Vec3> normals(mesh.positions.size());

    for (const xmesh::mesh::Triangle& t: mesh.triangles) {
        // Not normalized: its length is twice the area, the weight wanted
        const xmesh::geometry::Vec3 n = cross(mesh.positions[t[1]] - mesh.positions[t[0]], mesh.positions[t[2]] - mesh.positions[t[0]]);

        for (const std::uint32_t i: t)
            normals[i] = normals[i] + n;
    }
    for (xmesh::geometry::Vec3& n: normals)
        n = normalized(n);
    return normals;
}

void xmesh::mesh::drop_unused_positions(xmesh::mesh::Mesh& mesh)
{
    if (mesh.triangles.empty()) return;

    constexpr std::uint32_t unused = UINT32_MAX;
    std::vector<std::uint32_t> index(mesh.positions.size(), unused);
    std::vector<xmesh::geometry::Vec3> positions;
    std::vector<xmesh::mesh::Color> colors;
    const bool colored = mesh.colored();

    for (xmesh::mesh::Triangle& t: mesh.triangles) {
        for (std::uint32_t& i: t) {
            if (index[i] == unused) {
                index[i] = static_cast<std::uint32_t>(positions.size());
                positions.push_back(mesh.positions[i]);
                if (colored) colors.push_back(mesh.colors[i]);
            }
            i = index[i];
        }
    }
    mesh.positions = std::move(positions);
    mesh.colors = std::move(colors);
}

void xmesh::mesh::keep_triangles(xmesh::mesh::Mesh& mesh, const std::vector<bool>& keep)
{
    const bool textured = mesh.textured();
    const bool materials = mesh.materials.size() == mesh.triangles.size();
    std::size_t out = 0;

    for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
        if (!keep[i]) continue;
        mesh.triangles[out] = mesh.triangles[i];
        if (materials) mesh.materials[out] = mesh.materials[i];
        if (textured) {
            for (std::size_t c = 0; c < 3; ++c)
                mesh.uvs[out * 3 + c] = mesh.uvs[i * 3 + c];
        }
        ++out;
    }
    mesh.triangles.resize(out);
    if (materials) mesh.materials.resize(out);
    if (textured) mesh.uvs.resize(out * 3);
    // A surface with nothing kept is empty, not the cloud of its old points
    if (out == 0 && !keep.empty()) {
        mesh.positions.clear();
        mesh.colors.clear();
        return;
    }
    xmesh::mesh::drop_unused_positions(mesh);
}

void xmesh::mesh::append(xmesh::mesh::Mesh& mesh, const xmesh::mesh::Mesh& other)
{
    const std::uint32_t offset = static_cast<std::uint32_t>(mesh.positions.size());
    const std::uint32_t textures = static_cast<std::uint32_t>(mesh.textures.size());
    const std::size_t before = mesh.triangles.size();
    const bool colored = (mesh.positions.empty() || mesh.colored()) && other.colored();
    const bool textured = (before == 0 || mesh.textured()) && other.textured();

    mesh.positions.insert(mesh.positions.end(), other.positions.begin(), other.positions.end());
    if (colored) mesh.colors.insert(mesh.colors.end(), other.colors.begin(), other.colors.end());
    else mesh.colors.clear();
    for (const xmesh::mesh::Triangle& t: other.triangles)
        mesh.triangles.push_back({t[0] + offset, t[1] + offset, t[2] + offset});
    if (!textured) {
        mesh.uvs.clear();
        mesh.materials.clear();
        mesh.textures.clear();
        return;
    }
    mesh.materials.resize(before, 0);
    for (std::size_t i = 0; i < other.triangles.size(); ++i)
        mesh.materials.push_back(textures + (other.materials.empty() ? 0 : other.materials[i]));
    mesh.uvs.insert(mesh.uvs.end(), other.uvs.begin(), other.uvs.end());
    mesh.textures.insert(mesh.textures.end(), other.textures.begin(), other.textures.end());
}
