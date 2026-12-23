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
##  @file ply.cpp

File Description:
##  PLY reader (ascii, binary little endian) and binary writer
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/export/formats.hpp"
#include <algorithm>
#include <charconv>
#include <cstring>

namespace {

enum class Type { Int8, Uint8, Int16, Uint16, Int32, Uint32, Float32, Float64 };

struct Property {
    std::string name;
    Type type = Type::Float32;
    Type count = Type::Uint8; // of a list
    bool list = false;
};

struct Element {
    std::string name;
    std::size_t size = 0;
    std::vector<Property> properties;
};

[[noreturn]] void malformed(const std::string& why) // xstyle: ignore CPP-SINGLE-STATEMENT (helper of this file)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::Codec, "PLY: " + why);
}

Type type_named(std::string_view name)
{
    if (name == "char" || name == "int8") return Type::Int8;
    if (name == "uchar" || name == "uint8") return Type::Uint8;
    if (name == "short" || name == "int16") return Type::Int16;
    if (name == "ushort" || name == "uint16") return Type::Uint16;
    if (name == "int" || name == "int32") return Type::Int32;
    if (name == "uint" || name == "uint32") return Type::Uint32;
    if (name == "float" || name == "float32") return Type::Float32;
    if (name == "double" || name == "float64") return Type::Float64;
    malformed("unknown type " + std::string(name));
}

std::vector<std::string_view> words(std::string_view line)
{
    std::vector<std::string_view> result;
    std::size_t start = 0;

    while (start < line.size()) {
        const std::size_t end = std::min(line.find_first_of(" \t\r", start), line.size());

        if (end > start) result.push_back(line.substr(start, end - start));
        start = end + 1;
    }
    return result;
}

// The values of the body, one at a time, whatever the format
class Body {
    private:
        std::string_view _data;
        bool _ascii;

        // ------------ Function ---------- //
        // A binary value, little endian as every target
        template<typename T>
        double take_(void)
        {
            T value = {};

            if (this->_data.size() < sizeof(T)) malformed("truncated");
            std::memcpy(&value, this->_data.data(), sizeof(T));
            this->_data.remove_prefix(sizeof(T));
            return static_cast<double>(value);
        };

    public:
        // ---------- Pre-Function -------- //
        double next(const Type type);

        // ---------- Constructor --------- //
        Body(std::string_view data, const bool ascii): _data{data}, _ascii{ascii} { /* Nothing */ };
};

double Body::next(const Type type)
{
    if (this->_ascii) {
        const std::size_t start = this->_data.find_first_not_of(" \t\r\n");
        if (start == std::string_view::npos) malformed("truncated");
        this->_data.remove_prefix(start);

        double value = 0;
        const std::from_chars_result result = std::from_chars(this->_data.data(), this->_data.data() + this->_data.size(), value);
        if (result.ec != std::errc{}) malformed("not a number");
        this->_data.remove_prefix(static_cast<std::size_t>(result.ptr - this->_data.data()));
        return value;
    }

    switch (type) {
        case Type::Int8:    return this->take_<std::int8_t>();
        case Type::Uint8:   return this->take_<std::uint8_t>();
        case Type::Int16:   return this->take_<std::int16_t>();
        case Type::Uint16:  return this->take_<std::uint16_t>();
        case Type::Int32:   return this->take_<std::int32_t>();
        case Type::Uint32:  return this->take_<std::uint32_t>();
        case Type::Float32: return this->take_<float>();
        case Type::Float64: return this->take_<double>();
    }
    malformed("type");
}

struct Header {
    std::vector<Element> elements;
    std::vector<std::string> textures;
    std::size_t body = 0; // offset of the first value
    bool ascii = true;
};

Header read_header(std::string_view data)
{
    Header header;
    std::size_t start = 0;

    if (!data.starts_with("ply")) malformed("not a PLY file");
    while (true) {
        const std::size_t end = data.find('\n', start);
        if (end == std::string_view::npos) malformed("no end_header");

        const std::vector<std::string_view> line = words(data.substr(start, end - start));
        start = end + 1;
        if (line.empty()) continue;
        if (line[0] == "end_header") break;
        if (line[0] == "format" && line.size() >= 2) {
            if (line[1] != "ascii" && line[1] != "binary_little_endian") malformed("big endian is not read");
            header.ascii = line[1] == "ascii";
        } else if (line[0] == "comment" && line.size() >= 3 && line[1] == "TextureFile") {
            header.textures.emplace_back(line[2]);
        } else if (line[0] == "element" && line.size() == 3) {
            Element element;

            element.name = line[1];
            if (std::from_chars(line[2].data(), line[2].data() + line[2].size(), element.size).ec != std::errc{}) malformed("element size");
            header.elements.push_back(std::move(element));
        } else if (line[0] == "property" && !header.elements.empty()) {
            if (line.size() == 5 && line[1] == "list") {
                header.elements.back().properties.push_back({std::string(line[4]), type_named(line[3]), type_named(line[2]), true});
            } else if (line.size() == 3) {
                header.elements.back().properties.push_back({std::string(line[2]), type_named(line[1]), Type::Uint8, false});
            } else {
                malformed("property");
            }
        }
    }
    header.body = start;
    return header;
}

void read_vertices(Body& body, const Element& element, xmesh::mesh::Mesh& mesh)
{
    const bool colored = std::any_of(element.properties.begin(), element.properties.end(), [](const Property& p) {return p.name == "red";});

    for (std::size_t i = 0; i < element.size; ++i) {
        xmesh::geometry::Vec3 point;
        xmesh::mesh::Color color = {0, 0, 0};

        for (const Property& property: element.properties) {
            if (property.list) {
                for (double n = body.next(property.count); n > 0; --n) (void)body.next(property.type);
                continue;
            }

            const double value = body.next(property.type);

            if (property.name == "x") point.x = value;
            else if (property.name == "y") point.y = value;
            else if (property.name == "z") point.z = value;
            else if (property.name == "red") color[0] = static_cast<std::uint8_t>(std::clamp(value, 0.0, 255.0));
            else if (property.name == "green") color[1] = static_cast<std::uint8_t>(std::clamp(value, 0.0, 255.0));
            else if (property.name == "blue") color[2] = static_cast<std::uint8_t>(std::clamp(value, 0.0, 255.0));
        }
        mesh.positions.push_back(point);
        if (colored) mesh.colors.push_back(color);
    }
}

void read_faces(Body& body, const Element& element, xmesh::mesh::Mesh& mesh)
{
    for (std::size_t i = 0; i < element.size; ++i) {
        std::vector<double> indices;
        std::vector<double> coordinates;
        std::uint32_t texture = 0;

        for (const Property& property: element.properties) {
            if (!property.list) {
                const double value = body.next(property.type);

                if (property.name == "texnumber") texture = static_cast<std::uint32_t>(std::max(value, 0.0));
                continue;
            }

            std::vector<double>* list = property.name == "texcoord" ? &coordinates : (property.name.starts_with("vertex_ind") ? &indices : nullptr);
            const double n = body.next(property.count);

            if (n < 0 || n > 64) malformed("list too long");
            for (int k = 0; k < static_cast<int>(n); ++k) {
                const double value = body.next(property.type);
                if (list != nullptr) list->push_back(value);
            }
        }
        // Polygons become a fan of triangles
        for (std::size_t k = 1; k + 1 < indices.size(); ++k) {
            const std::size_t corners[3] = {0, k, k + 1};
            xmesh::mesh::Triangle triangle = {};

            for (std::size_t c = 0; c < 3; ++c) {
                if (indices[corners[c]] < 0 || indices[corners[c]] >= static_cast<double>(mesh.positions.size())) malformed("index out of range");
                triangle[c] = static_cast<std::uint32_t>(indices[corners[c]]);
                // v grows upwards in PLY, downwards here
                if (coordinates.size() == indices.size() * 2)
                    mesh.uvs.push_back({static_cast<float>(coordinates[corners[c] * 2]), static_cast<float>(1.0 - coordinates[corners[c] * 2 + 1])});
            }
            mesh.triangles.push_back(triangle);
            mesh.materials.push_back(texture);
        }
    }
}

} // namespace

_nodiscard xmesh::mesh::Mesh xmesh::io::read_ply(std::string_view data, const xmesh::io::Sibling& sibling)
{
    const Header header = read_header(data);
    Body body(data.substr(header.body), header.ascii);
    xmesh::mesh::Mesh mesh;

    for (const Element& element: header.elements) {
        // Each value takes at least a byte: a header cannot ask for more than the file holds
        if (!element.properties.empty() && element.size > data.size()) malformed("element larger than the file");
        if (element.name == "vertex") read_vertices(body, element, mesh);
        else if (element.name == "face") read_faces(body, element, mesh);
        else if (!element.properties.empty()) break; // unknown elements come last
    }
    if (sibling && mesh.uvs.size() == mesh.triangles.size() * 3) {
        for (const std::string& name: header.textures) {
            std::optional<std::string> file = sibling(name);
            if (!file) malformed("missing texture " + name);
            mesh.textures.push_back({name, std::move(*file)});
        }
    }
    if (mesh.textures.empty()) {
        mesh.uvs.clear();
        mesh.materials.clear();
    }
    xmesh::mesh::check_mesh(mesh);
    return mesh;
}

_nodiscard std::string xmesh::io::write_ply(const xmesh::mesh::Mesh& mesh, const double factor)
{
    const double scale = mesh.scaled ? factor : 1.0;
    const bool colored = mesh.colored();
    std::string out = "ply\nformat binary_little_endian 1.0\ncomment xmesh ";

    out += mesh.scaled ? "scaled" : "unscaled";
    out += "\nelement vertex " + std::to_string(mesh.positions.size()) + "\nproperty float x\nproperty float y\nproperty float z\n";
    if (colored) out += "property uchar red\nproperty uchar green\nproperty uchar blue\n";
    out += "element face " + std::to_string(mesh.triangles.size()) + "\nproperty list uchar uint vertex_indices\nend_header\n";
    out.reserve(out.size() + mesh.positions.size() * 15 + mesh.triangles.size() * 13);
    for (std::size_t i = 0; i < mesh.positions.size(); ++i) {
        const float point[3] = {static_cast<float>(mesh.positions[i].x * scale), static_cast<float>(mesh.positions[i].y * scale),
                                static_cast<float>(mesh.positions[i].z * scale)};

        out.append(reinterpret_cast<const char*>(point), sizeof(point));
        if (colored) out.append(reinterpret_cast<const char*>(mesh.colors[i].data()), 3);
    }
    for (const xmesh::mesh::Triangle& t: mesh.triangles) {
        out.push_back(3);
        out.append(reinterpret_cast<const char*>(t.data()), sizeof(std::uint32_t) * 3);
    }
    return out;
}
