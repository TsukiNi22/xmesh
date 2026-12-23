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
##  @file obj.cpp

File Description:
##  OBJ reader and writer, with their material file and textures
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/export/formats.hpp"
#include <algorithm>
#include <charconv>
#include <sstream>
#include <cstdio>
#include <map>

[[noreturn]] static void malformed(const std::string& why)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::Codec, "OBJ: " + why);
}

// "v", "v/vt", "v//vn" or "v/vt/vn", from 1 or negative from the end; returns <position, coordinate>, -1 = none
static std::array<long long, 2> corner(const std::string& word, const std::size_t positions, const std::size_t coordinates)
{
    std::array<long long, 2> result = {-1, -1};
    const std::size_t slash = word.find('/');
    const std::array<std::string_view, 2> parts = {
        std::string_view(word).substr(0, slash),
        slash == std::string::npos ? std::string_view{} : std::string_view(word).substr(slash + 1, word.find('/', slash + 1) - slash - 1),
    };

    for (std::size_t i = 0; i < 2; ++i) {
        const std::size_t size = i == 0 ? positions : coordinates;
        long long value = 0;

        if (parts[i].empty()) continue;
        if (std::from_chars(parts[i].data(), parts[i].data() + parts[i].size(), value).ec != std::errc{}) malformed("face");
        value = value < 0 ? static_cast<long long>(size) + value : value - 1;
        if (value < 0 || value >= static_cast<long long>(size)) malformed("index out of range");
        result[i] = value;
    }
    if (result[0] < 0) malformed("face without position");
    return result;
}

// <material name, texture name> of a .mtl
static std::map<std::string, std::string> read_materials(const std::string& text)
{
    std::map<std::string, std::string> materials;
    std::istringstream stream(text);
    std::string line;
    std::string name;

    while (std::getline(stream, line)) {
        std::istringstream words(line);
        std::string key;
        std::string value;
        std::string last;

        words >> key;
        while (words >> value) last = value; // map_Kd may have options before the file
        if (key == "newmtl") name = last;
        else if (key == "map_Kd" && !name.empty()) materials[name] = last;
    }
    return materials;
}

_nodiscard xmesh::mesh::Mesh xmesh::io::read_obj(std::string_view text, const xmesh::io::Sibling& sibling)
{
    xmesh::mesh::Mesh mesh;
    std::istringstream stream{std::string(text)};
    std::vector<xmesh::mesh::Uv> coordinates;
    std::map<std::string, std::string> materials;
    std::map<std::string, std::uint32_t> textures; // <texture name, index>
    std::uint32_t material = 0;
    std::string line;
    bool everyCorner = true;

    while (std::getline(stream, line)) {
        std::istringstream words(line);
        std::string key;

        words >> key;
        if (key == "v") {
            xmesh::geometry::Vec3 p;
            double r = 0;
            double g = 0;
            double b = 0;

            if (!(words >> p.x >> p.y >> p.z)) malformed("vertex");
            mesh.positions.push_back(p);
            if (words >> r >> g >> b) {
                const std::array<double, 3> rgb = {r, g, b};
                xmesh::mesh::Color color = {};

                for (std::size_t i = 0; i < rgb.size(); ++i)
                    color[i] = static_cast<std::uint8_t>(std::clamp(rgb[i] * 255.0, 0.0, 255.0));
                mesh.colors.push_back(color);
            }
        } else if (key == "vt") {
            float u = 0;
            float v = 0;

            if (!(words >> u >> v)) malformed("texture coordinate");
            coordinates.push_back({u, 1.0F - v});
        } else if (key == "f") {
            std::vector<std::array<long long, 2>> face;
            std::string word;

            while (words >> word)
                face.push_back(corner(word, mesh.positions.size(), coordinates.size()));
            for (std::size_t k = 1; k + 1 < face.size(); ++k) {
                xmesh::mesh::Triangle triangle = {};

                for (std::size_t c = 0; c < 3; ++c) {
                    const std::array<long long, 2>& point = face[c == 0 ? 0 : k + c - 1];

                    triangle[c] = static_cast<std::uint32_t>(point[0]);
                    everyCorner = everyCorner && point[1] >= 0;
                    mesh.uvs.push_back(point[1] >= 0 ? coordinates[static_cast<std::size_t>(point[1])] : xmesh::mesh::Uv{0, 0});
                }
                mesh.triangles.push_back(triangle);
                mesh.materials.push_back(material);
            }
        } else if (key == "mtllib" && sibling) {
            std::string name;

            words >> name;
            if (const std::optional<std::string> file = sibling(name)) materials = read_materials(*file);
        } else if (key == "usemtl" && sibling) {
            std::string name;

            words >> name;
            if (!materials.contains(name)) continue;

            const std::string& texture = materials.at(name);

            if (!textures.contains(texture)) {
                std::optional<std::string> file = sibling(texture);
                if (!file) malformed("missing texture " + texture);
                textures[texture] = static_cast<std::uint32_t>(mesh.textures.size());
                mesh.textures.push_back({texture, std::move(*file)});
            }
            material = textures.at(texture);
        }
    }
    if (mesh.colors.size() != mesh.positions.size()) mesh.colors.clear();
    if (mesh.textures.empty() || !everyCorner) {
        mesh.uvs.clear();
        mesh.materials.clear();
        mesh.textures.clear();
    }
    xmesh::mesh::check_mesh(mesh);
    return mesh;
}

_nodiscard std::vector<xmesh::io::NamedFile> xmesh::io::write_obj(const xmesh::mesh::Mesh& mesh, const std::string& stem, const double factor)
{
    const double scale = mesh.scaled ? factor : 1.0;
    const bool textured = mesh.textured();
    std::vector<xmesh::io::NamedFile> files(1);
    std::string& obj = files.front().data;
    char line[160];

    files.front().name = stem + ".obj";
    obj = std::string("# xmesh, ") + (mesh.scaled ? "scaled" : "unscaled") + "\n";
    if (textured) obj += "mtllib " + stem + ".mtl\n";
    for (std::size_t i = 0; i < mesh.positions.size(); ++i) {
        const xmesh::geometry::Vec3 p = mesh.positions[i] * scale;
        int size = std::snprintf(line, sizeof(line), "v %.6f %.6f %.6f", p.x, p.y, p.z);

        if (mesh.colored() && !textured) {
            const xmesh::mesh::Color& c = mesh.colors[i];
            (void)std::snprintf(line + size, sizeof(line) - static_cast<std::size_t>(size), " %.4f %.4f %.4f", c[0] / 255.0, c[1] / 255.0, c[2] / 255.0);
        }
        obj += line;
        obj += '\n';
    }
    if (!textured) {
        for (const xmesh::mesh::Triangle& t: mesh.triangles)
            obj += "f " + std::to_string(t[0] + 1) + " " + std::to_string(t[1] + 1) + " " + std::to_string(t[2] + 1) + "\n";
        return files;
    }

    std::string mtl;
    std::vector<xmesh::io::NamedFile> images;

    for (const xmesh::mesh::Uv& uv: mesh.uvs) {
        (void)std::snprintf(line, sizeof(line), "vt %.6f %.6f\n", uv[0], 1.0F - uv[1]);
        obj += line;
    }
    for (std::size_t m = 0; m < mesh.textures.size(); ++m) {
        const std::string extension = mesh.textures[m].data.starts_with("\x89PNG") ? ".png" : ".jpg";
        const std::string name = stem + "_" + std::to_string(m) + extension;

        mtl += "newmtl m" + std::to_string(m) + "\nKd 1 1 1\nmap_Kd " + name + "\n";
        images.push_back({name, mesh.textures[m].data});
        obj += "usemtl m" + std::to_string(m) + "\n";
        for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
            if ((mesh.materials.empty() ? 0 : mesh.materials[i]) != m) continue;
            obj += "f";
            for (std::size_t c = 0; c < 3; ++c)
                obj += " " + std::to_string(mesh.triangles[i][c] + 1) + "/" + std::to_string(i * 3 + c + 1);
            obj += "\n";
        }
    }
    files.push_back({stem + ".mtl", std::move(mtl)});
    files.insert(files.end(), std::make_move_iterator(images.begin()), std::make_move_iterator(images.end()));
    return files;
}
