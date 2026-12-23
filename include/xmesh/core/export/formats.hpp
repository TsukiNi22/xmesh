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
##  @file formats.hpp

File Description:
##  Mesh files: read PLY and OBJ, write GLB, OBJ, PLY and STL
\**************************************************************/

#ifndef XMESH_FORMATS_H
    #define XMESH_FORMATS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "../mesh/Mesh.hpp" // xmesh::mesh::Mesh
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <functional>       // std::function
    #include <optional>         // std::optional
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace xmesh::io { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
// File next to the mesh (texture, material), nullopt: missing. The name has no folder
using Sibling = std::function<std::optional<std::string>(const std::string&)>;

//----------------------------------------------------------------//
/* ENUM */
enum class Unit {
    Metre,
    Centimetre,
    Millimetre,
};

//----------------------------------------------------------------//
/* STRUCT */
struct NamedFile {
    std::string name;
    std::string data;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Readers: ascii and little endian. Throw Codec: malformed, truncated or out of range
_nodiscard xmesh::mesh::Mesh read_ply(std::string_view data, const xmesh::io::Sibling& sibling = {});
_nodiscard xmesh::mesh::Mesh read_obj(std::string_view text, const xmesh::io::Sibling& sibling = {});

// Writers. `factor` multiplies the positions (units), only used on a scaled mesh
_nodiscard std::string write_ply(const xmesh::mesh::Mesh& mesh, const double factor = 1.0);
_nodiscard std::string write_stl(const xmesh::mesh::Mesh& mesh, const double factor = 1000.0);
_nodiscard std::string write_glb(const xmesh::mesh::Mesh& mesh); // always metres, Y up
// The .obj, its .mtl and textures, all named after `stem`
_nodiscard std::vector<xmesh::io::NamedFile> write_obj(const xmesh::mesh::Mesh& mesh, const std::string& stem, const double factor = 1000.0);

// Throws InvalidArgument: not "m", "cm" or "mm"
_nodiscard xmesh::io::Unit unit_named(std::string_view name);
_nodiscard double unit_factor(const xmesh::io::Unit unit); // from metres

// .ply or .obj, with the textures next to it. Throws Read / Codec
_nodiscard xmesh::mesh::Mesh load_mesh(const std::filesystem::path& file);
// Format of the extension (.glb, .obj, .ply, .stl). Returns the files written.
// Throws InvalidArgument: unknown extension, or a file exists and `replace` is false. Throws Write
std::vector<std::filesystem::path> save_mesh(const xmesh::mesh::Mesh& mesh, const std::filesystem::path& file,
    const std::optional<xmesh::io::Unit> unit = std::nullopt, const bool replace = false);

} // namespace end

#endif /* XMESH_FORMATS_H */
