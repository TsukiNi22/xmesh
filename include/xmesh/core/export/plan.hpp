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
##  @file plan.hpp

File Description:
##  Floor plan written as SVG or PDF, on an A4 page at a usual scale
\**************************************************************/

#ifndef XMESH_EXPORT_PLAN_H
    #define XMESH_EXPORT_PLAN_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>       // _nodiscard
    #include "../mesh/floorplan.hpp" // xmesh::mesh::FloorPlan
    #include <filesystem>            // std::filesystem::path
    #include <string>                // std::string

namespace xmesh::io { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Printed at 100 %, a scaled plan is at the scale written on it (1:20, 1:50...)
_nodiscard std::string write_plan_svg(const xmesh::mesh::FloorPlan& plan);
_nodiscard std::string write_plan_pdf(const xmesh::mesh::FloorPlan& plan);
// .svg or .pdf, from the extension.
// Throws InvalidArgument: unknown extension, or the file exists and `replace` is false. Throws Write
void save_plan(const xmesh::mesh::FloorPlan& plan, const std::filesystem::path& file, const bool replace = false);

} // namespace end

#endif /* XMESH_EXPORT_PLAN_H */
