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
##  @file Mesh.hpp

File Description:
##  Triangle mesh with its colours and textures
\**************************************************************/

#ifndef XMESH_MESH_H
    #define XMESH_MESH_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _hot, _nodiscard
    #include "../geometry/Vector.hpp"   // xmesh::geometry::Vec3, Similarity
    #include <cstddef>                  // std::size_t
    #include <cstdint>                  // std::uint32_t, std::uint8_t
    #include <string>                   // std::string
    #include <vector>                   // std::vector
    #include <array>                    // std::array

namespace xmesh::mesh { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Triangle = std::array<std::uint32_t, 3>; // indices of positions, counter clockwise seen from outside
using Color = std::array<std::uint8_t, 3>; // <red, green, blue>
using Uv = std::array<float, 2>; // (0, 0) at the top left of the texture, as glTF

//----------------------------------------------------------------//
/* STRUCT */
struct Texture {
    std::string name; // file name, ex: "textured_0.png"
    std::string data; // the PNG or JPEG file
};

struct Bounds {
    xmesh::geometry::Vec3 low;
    xmesh::geometry::Vec3 high;

    _nodiscard inline xmesh::geometry::Vec3 size(void) const   {return this->high - this->low;};
    _nodiscard inline xmesh::geometry::Vec3 centre(void) const {return (this->low + this->high) * 0.5;};
};

struct Mesh {
    std::vector<xmesh::geometry::Vec3> positions; // meters once scaled, Y up
    std::vector<xmesh::mesh::Triangle> triangles; // empty: a point cloud
    std::vector<xmesh::mesh::Color> colors; // per position, or empty
    std::vector<xmesh::mesh::Uv> uvs; // 3 per triangle (corners), or empty
    std::vector<std::uint32_t> materials; // texture of each triangle, or empty: all of the first one
    std::vector<xmesh::mesh::Texture> textures;
    bool scaled = false; // false: the unit is the one of the reconstruction, written "unscaled" in the files

    _nodiscard inline bool textured(void) const {return !this->textures.empty() && this->uvs.size() == this->triangles.size() * 3;};
    _nodiscard inline bool colored(void) const  {return this->colors.size() == this->positions.size() && !this->colors.empty();};
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Throws Codec: an index out of range or an attribute of the wrong size. Every reader ends with it
void check_mesh(const xmesh::mesh::Mesh& mesh);
_nodiscard xmesh::mesh::Bounds bounds(const xmesh::mesh::Mesh& mesh);
// Moves every point; a mirrored result is never produced (the rotation is proper)
void transform(xmesh::mesh::Mesh& mesh, const xmesh::geometry::Similarity& similarity);
// A directed edge in one number
_nodiscard inline std::uint64_t edge_key(const std::uint32_t from, const std::uint32_t to) {return (static_cast<std::uint64_t>(from) << 32) | to;};
// Unit normal of each position, weighted by the area of its triangles
_nodiscard std::vector<xmesh::geometry::Vec3> vertex_normals(const xmesh::mesh::Mesh& mesh);
// Removes the positions no triangle uses (a point cloud is left as it is)
void drop_unused_positions(xmesh::mesh::Mesh& mesh);
// Keeps the triangles where keep[i] is true, with their corners and materials, then drops the unused positions
void keep_triangles(xmesh::mesh::Mesh& mesh, const std::vector<bool>& keep);
// Adds `other`: textures, corners and colours of both are kept
void append(xmesh::mesh::Mesh& mesh, const xmesh::mesh::Mesh& other);

} // namespace end

#endif /* XMESH_MESH_H */
