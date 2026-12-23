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
##  @file parse.hpp

File Description:
##  Points, lengths and segments typed on the command line
\**************************************************************/

#ifndef XMESH_PARSE_H
    #define XMESH_PARSE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>               // _nodiscard
    #include "../core/geometry/Vector.hpp"   // xmesh::geometry::Vec3
    #include "../core/scale/scale.hpp"       // xmesh::scale::Segment
    #include <string_view>                   // std::string_view
    #include <vector>                        // std::vector

namespace xmesh::app { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// All throw InvalidArgument on what they cannot read
_nodiscard double parse_length(std::string_view text); // "250", "250mm", "25cm", "0.25m" -> metres, no unit: mm
_nodiscard xmesh::geometry::Vec3 parse_point(std::string_view text); // "x,y,z"
_nodiscard std::vector<xmesh::geometry::Vec3> parse_points(std::string_view text); // separated by ';'
_nodiscard std::vector<xmesh::scale::Segment> parse_segments(std::string_view text); // "x,y,z:x,y,z:length" separated by ';'

} // namespace end

#endif /* XMESH_PARSE_H */
