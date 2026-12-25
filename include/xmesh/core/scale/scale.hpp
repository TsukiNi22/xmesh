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
##  @file scale.hpp

File Description:
##  Real scale of a model: known distances, known objects, printed markers, poses of the phone
\**************************************************************/

#ifndef XMESH_SCALE_H
    #define XMESH_SCALE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>        // _nodiscard
    #include "../geometry/Vector.hpp" // xmesh::geometry::Vec3, xmesh::geometry::Similarity
    #include "../recon/sparse.hpp"    // xmesh::recon::View
    #include <string_view>            // std::string_view
    #include <filesystem>             // std::filesystem::path
    #include <functional>             // std::function
    #include <stop_token>             // std::stop_token
    #include <optional>               // std::optional
    #include <cstddef>                // std::size_t
    #include <string>                 // std::string
    #include <vector>                 // std::vector
    #include <array>                  // std::array
    #include <span>                   // std::span
    #include <map>                    // std::map

namespace xmesh::scale { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Progress = std::function<void(std::size_t done, std::size_t total)>; // photos read

//----------------------------------------------------------------//
/* ENUM */
enum class Source {
    None, // unscaled
    Distance, // measured by the user
    Reference, // bank card, A4 sheet
    Marker, // printed ArUco
    Poses, // ARCore
};

//----------------------------------------------------------------//
/* STRUCT */
// Two points of the model and the real distance between them
struct Segment {
    xmesh::geometry::Vec3 a;
    xmesh::geometry::Vec3 b;
    double length = 0; // metres
};

struct Estimate {
    xmesh::scale::Source source = xmesh::scale::Source::None;
    double factor = 1.0; // model units to metres
    double residual = 0.0; // worst disagreement of a measure, metres
    std::size_t measures = 0; // 1: nothing checks it
    std::vector<std::string> warnings; // why it is doubted: value, limit and what to do
};

// The 4 corners of a marker as one photo shows them
struct Sighting {
    const xmesh::recon::View* view = nullptr;
    std::array<std::array<double, 2>, 4> corners = {}; // pixels
};

struct MarkerSides {
    std::vector<xmesh::scale::Segment> segments;
    std::vector<std::string> warnings;
};

struct Reference {
    std::string_view name;
    double width = 0; // metres, the long side
    double height = 0;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard std::string_view source_name(const xmesh::scale::Source source);
_nodiscard xmesh::scale::Source source_named(std::string_view name); // unknown: None

// "card" (ID-1: bank card) or "a4". Throws InvalidArgument
_nodiscard xmesh::scale::Reference reference_named(std::string_view name);

// Least squares on all the segments, nullopt: no usable segment. Measures and objects that disagree are warned
_nodiscard std::optional<xmesh::scale::Estimate> from_segments(std::span<const xmesh::scale::Segment> segments,
    const xmesh::scale::Source source = xmesh::scale::Source::Distance);
// The 4 corners of the object, in order around it. The longer sides are the width
_nodiscard std::vector<xmesh::scale::Segment> reference_segments(std::span<const xmesh::geometry::Vec3> corners,
    const xmesh::scale::Reference& reference);

// Sides of the markers `seen` (<marker id, photos>), `size` in metres. Photos that do not agree are not used,
// a marker left on too few gives no side
_nodiscard xmesh::scale::MarkerSides marker_sides(const std::map<int, std::vector<xmesh::scale::Sighting>>& seen, const double size);
// The same from the photos. About a second a photo of 3200 px:
// `progress` is told before each one, a stop requested gives no segment
_nodiscard xmesh::scale::MarkerSides marker_segments(const std::vector<xmesh::recon::View>& views,
    const std::filesystem::path& images, const double size, const xmesh::scale::Progress& progress = {},
    const std::stop_token& stop = {});

// Model to the metric, gravity aligned world of ARCore. <image name, camera position>. nullopt: under 3 matches.
// Positions far from the fit of the others (lost tracking) are left out
_nodiscard std::optional<std::pair<xmesh::geometry::Similarity, xmesh::scale::Estimate>> from_poses(
    const std::vector<xmesh::recon::View>& views, const std::map<std::string, xmesh::geometry::Vec3>& poses);

// Turns the mean up direction of the photos to +Y: the phone is mostly held upright. Identity without views
_nodiscard xmesh::geometry::Similarity upright(const std::vector<xmesh::recon::View>& views);

} // namespace end

#endif /* XMESH_SCALE_H */
