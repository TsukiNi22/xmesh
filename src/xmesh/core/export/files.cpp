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
##  @file files.cpp

File Description:
##  Binary STL, units, and the mesh files by their extension
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/export/formats.hpp"
#include "x/app/paths/files.hpp"
#include "x/app/text.hpp"

// Meshes and textures are far larger than the default limit of x::app::read_file
static constexpr std::size_t LIMIT = std::size_t{2} * 1024 * 1024 * 1024;

_nodiscard std::string xmesh::io::write_stl(const xmesh::mesh::Mesh& mesh, const double factor)
{
    const double scale = mesh.scaled ? factor : 1.0;
    std::string out = mesh.scaled ? "xmesh" : "xmesh unscaled";
    const std::uint32_t count = static_cast<std::uint32_t>(mesh.triangles.size());

    out.resize(80, ' '); // the fixed header
    out.append(reinterpret_cast<const char*>(&count), 4);
    out.reserve(84 + mesh.triangles.size() * 50);
    for (const xmesh::mesh::Triangle& t: mesh.triangles) {
        const xmesh::geometry::Vec3 a = mesh.positions[t[0]] * scale;
        const xmesh::geometry::Vec3 b = mesh.positions[t[1]] * scale;
        const xmesh::geometry::Vec3 c = mesh.positions[t[2]] * scale;
        const xmesh::geometry::Vec3 n = normalized(cross(b - a, c - a));
        float values[12];
        std::size_t i = 0;

        for (const xmesh::geometry::Vec3& v: {n, a, b, c}) {
            values[i++] = static_cast<float>(v.x);
            values[i++] = static_cast<float>(v.y);
            values[i++] = static_cast<float>(v.z);
        }
        out.append(reinterpret_cast<const char*>(values), sizeof(values));
        out.append(2, '\0');
    }
    return out;
}

_nodiscard xmesh::io::Unit xmesh::io::unit_named(std::string_view name)
{
    if (name == "m") return xmesh::io::Unit::Metre;
    if (name == "cm") return xmesh::io::Unit::Centimetre;
    if (name == "mm") return xmesh::io::Unit::Millimetre;
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "unit: m, cm or mm, not " + std::string(name));
}

_nodiscard double xmesh::io::unit_factor(const xmesh::io::Unit unit)
{
    switch (unit) {
        case xmesh::io::Unit::Metre:      return 1.0;
        case xmesh::io::Unit::Centimetre: return 100.0;
        case xmesh::io::Unit::Millimetre: return 1000.0;
    }
    return 1.0;
}

_nodiscard xmesh::mesh::Mesh xmesh::io::load_mesh(const std::filesystem::path& file)
{
    const std::optional<std::string> data = x::app::read_file(file, LIMIT);
    const std::string extension = x::app::lower(file.extension().string());

    if (!data) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no such file: " + file.string());

    // Only files next to the mesh: a name never leads elsewhere
    const xmesh::io::Sibling sibling = [&file](const std::string& name) -> std::optional<std::string> {
        if (name.empty() || std::filesystem::path(name).filename().string() != name || name.find('\\') != std::string::npos) return std::nullopt;
        return x::app::read_file(file.parent_path() / name, LIMIT);
    };

    if (extension == ".ply") return xmesh::io::read_ply(*data, sibling);
    if (extension == ".obj") return xmesh::io::read_obj(*data, sibling);
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "only .ply and .obj meshes are read: " + file.string());
}

std::vector<std::filesystem::path> xmesh::io::save_mesh(const xmesh::mesh::Mesh& mesh, const std::filesystem::path& file,
    const std::optional<xmesh::io::Unit> unit, const bool replace)
{
    const std::string extension = x::app::lower(file.extension().string());
    const bool printing = extension == ".stl" || extension == ".obj";
    // Printing tools expect millimetres, the others metres
    const double factor = xmesh::io::unit_factor(unit.value_or(printing ? xmesh::io::Unit::Millimetre : xmesh::io::Unit::Metre));
    std::vector<xmesh::io::NamedFile> files;
    std::vector<std::filesystem::path> written;

    if (extension == ".obj") files = xmesh::io::write_obj(mesh, file.stem().string(), factor);
    else if (extension == ".glb") files = {{file.filename().string(), xmesh::io::write_glb(mesh)}};
    else if (extension == ".ply") files = {{file.filename().string(), xmesh::io::write_ply(mesh, factor)}};
    else if (extension == ".stl") files = {{file.filename().string(), xmesh::io::write_stl(mesh, factor)}};
    else throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "export to .glb, .obj, .ply or .stl: " + file.string());

    // All checked before the first write: nothing is half replaced
    for (const xmesh::io::NamedFile& entry: files) {
        const std::filesystem::path target = file.parent_path() / (entry.name == files.front().name ? file.filename().string() : entry.name);

        if (!replace && std::filesystem::exists(target))
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "the file exists: " + target.string());
        written.push_back(target);
    }
    for (std::size_t i = 0; i < files.size(); ++i)
        x::app::write_file(written[i], files[i].data, x::app::Access::Shared);
    return written;
}
