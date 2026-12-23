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
##  @file compare.hpp

File Description:
##  Distances between two aligned scans, their figures and the coloured copy that shows them
\**************************************************************/

#ifndef XMESH_COMPARE_H
    #define XMESH_COMPARE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include "Mesh.hpp"        // xmesh::mesh::Mesh
    #include <vector>          // std::vector
    #include <span>            // std::span

namespace xmesh::mesh { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// Distances of one scan to the other, in the units of the model
struct Deviation {
    double mean = 0.0;
    double median = 0.0;
    double high = 0.0; // 95 % of the points are closer
    double largest = 0.0;
    double within = 0.0; // share of the points within the tolerance
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// From each point of `compared` to the surface of `reference` (to its points for a cloud), a little over at most
// by 1/500 of the diagonal. Throws InvalidArgument: an empty mesh
_nodiscard std::vector<double> surface_distances(const xmesh::mesh::Mesh& compared, const xmesh::mesh::Mesh& reference);
// Throws InvalidArgument: no distance, or a tolerance not above 0
_nodiscard xmesh::mesh::Deviation deviation(std::span<const double> distances, const double tolerance);
// The mesh coloured by distance, without textures: green up to the tolerance, yellow at twice, red from 3 times.
// Throws InvalidArgument: not one distance per point, or a tolerance not above 0
_nodiscard xmesh::mesh::Mesh heat_map(const xmesh::mesh::Mesh& mesh, std::span<const double> distances, const double tolerance);

} // namespace end

#endif /* XMESH_COMPARE_H */
