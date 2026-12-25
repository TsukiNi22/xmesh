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
##  @file limits.hpp

File Description:
##  Limits past which a scale is doubted: all of them here
\**************************************************************/

#ifndef XMESH_LIMITS_H
    #define XMESH_LIMITS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #include <cstddef> // std::size_t

namespace xmesh::scale { // namespace start

//----------------------------------------------------------------//
/* DEFINE */
/* phone positions */
inline constexpr std::size_t POSES_FEW = 10; // used by the fit: under it, warned
inline constexpr double POSES_SPREAD = 0.5; // metres between the two farthest: under it, warned
inline constexpr std::size_t POSES_ROBUST = 6; // under it, none is left out
inline constexpr double POSES_OUTLIER = 3.0; // times the middle gap: left out of the fit
inline constexpr double POSES_OUTLIER_FLOOR = 0.02; // metres: a gap under it is never left out
inline constexpr double POSES_LEFT_OUT = 0.2; // share left out: over it, warned
/* printed markers */
inline constexpr std::size_t MARKER_VIEWS = 4; // photos a marker must be seen well on
inline constexpr double MARKER_REPROJECTION = 4.0; // pixels: a photo further off is not used (limit of COLMAP for its own points)
inline constexpr double MARKER_PIXELS = 60.0; // width on the photos: under it, warned
inline constexpr double MARKER_SIDES = 0.01; // share between the 4 sides: over it, warned
/* measures */
inline constexpr double MEASURE_GAP = 0.01; // share of a length given: over it, warned
inline constexpr double SIZE_DIFFERENCE = 0.01; // share between two scaled scans: over it, warned

} // namespace end

#endif /* XMESH_LIMITS_H */
