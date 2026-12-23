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
##  @file splat.hpp

File Description:
##  Gaussian splats: the .ply of the trainers, the .splat of the web viewers, moved and scaled
\**************************************************************/

#ifndef XMESH_SPLAT_H
    #define XMESH_SPLAT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>        // _nodiscard
    #include "../geometry/Vector.hpp" // xmesh::geometry::Vec3, Similarity
    #include "../mesh/Mesh.hpp"       // xmesh::mesh::Mesh
    #include <string_view>            // std::string_view
    #include <filesystem>             // std::filesystem::path
    #include <string>                 // std::string
    #include <vector>                 // std::vector
    #include <array>                  // std::array

namespace xmesh::io { // namespace start

//----------------------------------------------------------------//
/* DEFINE */
// Constant of the first spherical harmonic: colour = 0.5 + HARMONIC * f_dc
inline constexpr double HARMONIC = 0.28209479177387814;

//----------------------------------------------------------------//
/* STRUCT */
// Only the base colour is kept: the view dependent part does not survive a rotation as it is
struct Splat {
    xmesh::geometry::Vec3 position;
    std::array<double, 3> scale = {}; // size along its axes
    std::array<double, 4> rotation = {1.0, 0.0, 0.0, 0.0}; // unit quaternion (w, x, y, z)
    std::array<double, 3> color = {}; // 0 to 1
    double opacity = 0.0; // 0 to 1
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// read_splat_ply() of a file. Throws Read / Codec / Empty
_nodiscard std::vector<xmesh::io::Splat> load_splats(const std::filesystem::path& file);
// Binary or ascii. Entries holding no number are dropped. Throws Codec: not a splat .ply. Throws Empty: no splat
_nodiscard std::vector<xmesh::io::Splat> read_splat_ply(std::string_view data);
void move_splats(std::vector<xmesh::io::Splat>& splats, const xmesh::geometry::Similarity& similarity);
// The .splat layout: 32 bytes each, the most visible first
_nodiscard std::string write_splat(const std::vector<xmesh::io::Splat>& splats);
// The .ply layout of the trainers, base colour only
_nodiscard std::string write_splat_ply(const std::vector<xmesh::io::Splat>& splats);
// .splat or .ply. Throws InvalidArgument: unknown extension, or the file exists and `replace` is false. Throws Write
void save_splats(const std::vector<xmesh::io::Splat>& splats, const std::filesystem::path& file, const bool replace = false);
// The centres of the splats that show, as a point cloud: what the viewers of xmesh draw
_nodiscard xmesh::mesh::Mesh splat_points(const std::vector<xmesh::io::Splat>& splats, const bool scaled);

} // namespace end

#endif /* XMESH_SPLAT_H */
