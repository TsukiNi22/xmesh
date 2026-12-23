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
##  @file measure.hpp

File Description:
##  Lengths, areas and volumes of picked points and of a whole model
\**************************************************************/

#ifndef XMESH_MEASURE_H
    #define XMESH_MEASURE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "x/app/settings/access.hpp" // x::app::Value
    #include "Mesh.hpp"                  // xmesh::mesh::Mesh, xmesh::geometry::Vec3
    #include <optional>                  // std::optional
    #include <cstddef>                   // std::size_t
    #include <utility>                   // std::pair
    #include <string>                    // std::string
    #include <vector>                    // std::vector
    #include <span>                      // std::span

namespace xmesh::mesh { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Line = std::pair<std::string, std::string>; // <name of the figure, value with its unit>

//----------------------------------------------------------------//
/* STRUCT */
// Picked points, in the units of the model (metres once scaled)
struct Measure {
    std::size_t points = 0;
    double length = 0.0; // from point to point, in order
    std::optional<double> perimeter; // closed outline, 3 points or more
    std::optional<double> area; // of this outline
    std::optional<double> height; // of the height point above the plane of the outline
    std::optional<double> volume; // area x height
};

// The whole model
struct Figures {
    double surface = 0.0;
    std::optional<double> volume; // closed models only
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Throws InvalidArgument: less than 2 points, a height with less than 3, a coordinate that is not finite
_nodiscard xmesh::mesh::Measure measure(std::span<const xmesh::geometry::Vec3> points, const std::optional<xmesh::geometry::Vec3>& height = std::nullopt);
_nodiscard xmesh::mesh::Figures figures(const xmesh::mesh::Mesh& mesh);
// An unscaled model has no unit: "units"
_nodiscard std::string length_text(const double value, const bool scaled);
_nodiscard std::string area_text(const double value, const bool scaled);
_nodiscard std::string volume_text(const double value, const bool scaled);
// The figures that exist, ready to be shown
_nodiscard std::vector<xmesh::mesh::Line> measure_lines(const xmesh::mesh::Measure& measure, const bool scaled);
_nodiscard std::vector<xmesh::mesh::Line> figure_lines(const xmesh::mesh::Figures& figures, const bool scaled);
_nodiscard x::app::Value measure_json(const xmesh::mesh::Measure& measure, const bool scaled);
_nodiscard x::app::Value figures_json(const xmesh::mesh::Figures& figures, const bool scaled);

} // namespace end

#endif /* XMESH_MEASURE_H */
