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
##  @file floorplan.hpp

File Description:
##  Floor plan of a room: the walls cut by a horizontal plane, seen from above
\**************************************************************/

#ifndef XMESH_FLOORPLAN_H
    #define XMESH_FLOORPLAN_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include "Mesh.hpp"        // xmesh::mesh::Mesh
    #include <optional>        // std::optional
    #include <vector>          // std::vector

namespace xmesh::mesh { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Point2 {
    double x = 0.0; // to the right
    double y = 0.0; // down the page: the z of the model
};

//----------------------------------------------------------------//
/* TYPEDEF */
using Outline = std::vector<xmesh::mesh::Point2>; // closed when its last point is its first

//----------------------------------------------------------------//
/* STRUCT */
struct FloorPlan {
    std::vector<xmesh::mesh::Outline> walls;
    xmesh::mesh::Point2 low;
    xmesh::mesh::Point2 high;
    double floor = 0.0; // height of the floor in the model
    double cut = 0.0; // height of the cut above the floor
    bool scaled = false; // lengths are metres
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Lowest large surface facing up, the bottom of the mesh when there is none
_nodiscard double floor_height(const xmesh::mesh::Mesh& mesh);
// `height` above the floor (default: 1.2 m, half of a model lower than that or without scale).
// Throws InvalidArgument: height not above 0. Throws InvalidAction: a point cloud, or nothing at this height
_nodiscard xmesh::mesh::FloorPlan floor_plan(const xmesh::mesh::Mesh& mesh, const std::optional<double>& height = std::nullopt);

} // namespace end

#endif /* XMESH_FLOORPLAN_H */
