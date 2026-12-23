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
##  @file glb.cpp

File Description:
##  Binary glTF 2.0: one primitive per texture, vertices split where the texture coordinates differ
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/export/formats.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <map>

namespace {

using Json = nlohmann::json;

// The binary chunk and the views and accessors describing it
struct Binary {
    std::string data;
    Json views = Json::array();
    Json accessors = Json::array();

    // Returns the index of the view; 4 bytes aligned
    std::size_t view(const void* bytes, const std::size_t size, const int target)
    {
        Json entry = {{"buffer", 0}, {"byteOffset", this->data.size()}, {"byteLength", size}};

        if (target != 0) entry["target"] = target;
        this->data.append(static_cast<const char*>(bytes), size);
        this->data.resize((this->data.size() + 3) / 4 * 4, '\0');
        this->views.push_back(entry);
        return this->views.size() - 1;
    }

    std::size_t accessor(Json entry)
    {
        this->accessors.push_back(std::move(entry));
        return this->accessors.size() - 1;
    }
};

// The vertices of one primitive
struct Part {
    std::vector<float> positions;
    std::vector<float> normals;
    std::vector<float> uvs;
    std::vector<std::uint8_t> colors;
    std::vector<std::uint32_t> indices;
};

Json primitive(const Part& part, Binary& binary)
{
    constexpr int array = 34962;
    constexpr int element = 34963;
    constexpr int floating = 5126;
    const std::size_t count = part.positions.size() / 3;
    std::array<float, 3> low = {0, 0, 0};
    std::array<float, 3> high = {0, 0, 0};
    Json attributes;

    for (std::size_t i = 0; i < part.positions.size(); ++i) {
        const std::size_t axis = i % 3;

        if (i < 3) low[axis] = high[axis] = part.positions[i];
        low[axis] = std::min(low[axis], part.positions[i]);
        high[axis] = std::max(high[axis], part.positions[i]);
    }
    attributes["POSITION"] = binary.accessor({{"bufferView", binary.view(part.positions.data(), part.positions.size() * 4, array)},
        {"componentType", floating}, {"count", count}, {"type", "VEC3"}, {"min", low}, {"max", high}});
    if (!part.normals.empty()) {
        attributes["NORMAL"] = binary.accessor({{"bufferView", binary.view(part.normals.data(), part.normals.size() * 4, array)},
            {"componentType", floating}, {"count", count}, {"type", "VEC3"}});
    }
    if (!part.uvs.empty()) {
        attributes["TEXCOORD_0"] = binary.accessor({{"bufferView", binary.view(part.uvs.data(), part.uvs.size() * 4, array)},
            {"componentType", floating}, {"count", count}, {"type", "VEC2"}});
    }
    if (!part.colors.empty()) {
        attributes["COLOR_0"] = binary.accessor({{"bufferView", binary.view(part.colors.data(), part.colors.size(), array)},
            {"componentType", 5121}, {"normalized", true}, {"count", count}, {"type", "VEC4"}});
    }

    Json result = {{"attributes", attributes}, {"mode", part.indices.empty() ? 0 : 4}};

    if (!part.indices.empty()) {
        result["indices"] = binary.accessor({{"bufferView", binary.view(part.indices.data(), part.indices.size() * 4, element)},
            {"componentType", 5125}, {"count", part.indices.size()}, {"type", "SCALAR"}});
    }
    return result;
}

void add_vertex(Part& part, const xmesh::mesh::Mesh& mesh, const std::vector<xmesh::geometry::Vec3>& normals, const std::uint32_t i)
{
    const xmesh::geometry::Vec3& p = mesh.positions[i];

    part.positions.insert(part.positions.end(), {static_cast<float>(p.x), static_cast<float>(p.y), static_cast<float>(p.z)});
    if (!normals.empty()) {
        // glTF wants unit normals: a point of flat triangles only gets one up
        const xmesh::geometry::Vec3 n = normals[i].length() > 0.5 ? normals[i] : xmesh::geometry::Vec3{0, 1, 0};
        part.normals.insert(part.normals.end(), {static_cast<float>(n.x), static_cast<float>(n.y), static_cast<float>(n.z)});
    }
    if (mesh.colored() && !mesh.textured()) part.colors.insert(part.colors.end(), {mesh.colors[i][0], mesh.colors[i][1], mesh.colors[i][2], 255});
}

std::vector<Part> split(const xmesh::mesh::Mesh& mesh)
{
    const bool textured = mesh.textured();
    const std::vector<xmesh::geometry::Vec3> normals = mesh.triangles.empty() ? std::vector<xmesh::geometry::Vec3>{} : xmesh::mesh::vertex_normals(mesh);
    std::vector<Part> parts(textured ? mesh.textures.size() : 1);
    std::vector<std::map<std::array<std::uint32_t, 3>, std::uint32_t>> seen(parts.size()); // <position, u bits, v bits>

    if (mesh.triangles.empty()) {
        for (std::uint32_t i = 0; i < mesh.positions.size(); ++i)
            add_vertex(parts.front(), mesh, normals, i);
        return parts;
    }
    for (std::size_t t = 0; t < mesh.triangles.size(); ++t) {
        const std::size_t m = textured && !mesh.materials.empty() ? mesh.materials[t] : 0;
        Part& part = parts[m];

        for (std::size_t c = 0; c < 3; ++c) {
            const std::uint32_t i = mesh.triangles[t][c];
            const xmesh::mesh::Uv uv = textured ? mesh.uvs[t * 3 + c] : xmesh::mesh::Uv{0, 0};
            const std::array<std::uint32_t, 3> key = {i, std::bit_cast<std::uint32_t>(uv[0]), std::bit_cast<std::uint32_t>(uv[1])};
            const auto [it, added] = seen[m].try_emplace(key, static_cast<std::uint32_t>(part.positions.size() / 3));

            if (added) {
                add_vertex(part, mesh, normals, i);
                if (textured) part.uvs.insert(part.uvs.end(), {uv[0], uv[1]});
            }
            part.indices.push_back(it->second);
        }
    }
    return parts;
}

void append_chunk(std::string& out, const std::uint32_t type, std::string_view data)
{
    const std::uint32_t size = static_cast<std::uint32_t>(data.size());

    out.append(reinterpret_cast<const char*>(&size), 4);
    out.append(reinterpret_cast<const char*>(&type), 4);
    out.append(data);
}

} // namespace

_nodiscard std::string xmesh::io::write_glb(const xmesh::mesh::Mesh& mesh)
{
    const std::vector<Part> parts = split(mesh);
    Binary binary;
    Json primitives = Json::array();
    Json materials = Json::array();
    Json textures = Json::array();
    Json images = Json::array();

    for (std::size_t m = 0; m < parts.size(); ++m) {
        if (parts[m].positions.empty()) continue;

        Json entry = primitive(parts[m], binary);
        Json pbr = {{"metallicFactor", 0.0}, {"roughnessFactor", 1.0}};

        if (mesh.textured()) {
            const xmesh::mesh::Texture& texture = mesh.textures[m];
            const std::size_t view = binary.view(texture.data.data(), texture.data.size(), 0);

            images.push_back({{"bufferView", view}, {"mimeType", texture.data.starts_with("\x89PNG") ? "image/png" : "image/jpeg"}});
            textures.push_back({{"source", images.size() - 1}});
            pbr["baseColorTexture"] = {{"index", textures.size() - 1}};
        }
        materials.push_back({{"pbrMetallicRoughness", pbr}, {"doubleSided", true}});
        entry["material"] = materials.size() - 1;
        primitives.push_back(entry);
    }

    Json document = {
        {"asset", {{"version", "2.0"}, {"generator", "xmesh"}, {"extras", {{"scaled", mesh.scaled}}}}},
        {"scene", 0},
        {"scenes", Json::array({{{"nodes", primitives.empty() ? Json::array() : Json::array({0})}}})},
    };

    // An empty array is not allowed by glTF
    if (!primitives.empty()) {
        document["nodes"] = Json::array({{{"mesh", 0}, {"name", mesh.scaled ? "model" : "model (unscaled)"}}});
        document["meshes"] = Json::array({{{"primitives", primitives}}});
        document["materials"] = materials;
        document["accessors"] = binary.accessors;
        document["bufferViews"] = binary.views;
        document["buffers"] = Json::array({{{"byteLength", binary.data.size()}}});
    }
    if (!images.empty()) {
        document["images"] = images;
        document["textures"] = textures;
    }

    std::string json = document.dump();
    std::string out = "glTF";

    json.resize((json.size() + 3) / 4 * 4, ' ');

    const std::uint32_t header[2] = {2, static_cast<std::uint32_t>(12 + 8 + json.size() + (binary.data.empty() ? 0 : 8 + binary.data.size()))};

    out.append(reinterpret_cast<const char*>(header), sizeof(header));
    append_chunk(out, 0x4E4F534A, json); // "JSON"
    if (!binary.data.empty()) append_chunk(out, 0x004E4942, binary.data); // "BIN"
    return out;
}
