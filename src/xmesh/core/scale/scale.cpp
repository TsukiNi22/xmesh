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
##  @file scale.cpp

File Description:
##  Scale from measured segments, from ARCore poses, and the upright rotation
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/geometry/align.hpp"
#include "xmesh/core/scale/scale.hpp"
#include <algorithm>
#include <array>
#include <cmath>

static constexpr std::array<std::pair<xmesh::scale::Source, std::string_view>, 5> SOURCES = {{
    {xmesh::scale::Source::None, "unscaled"},
    {xmesh::scale::Source::Distance, "distance"},
    {xmesh::scale::Source::Reference, "reference"},
    {xmesh::scale::Source::Marker, "marker"},
    {xmesh::scale::Source::Poses, "poses"},
}};

_nodiscard std::string_view xmesh::scale::source_name(const xmesh::scale::Source source)
{
    for (const auto &[value, name]: SOURCES)
        if (value == source) return name;
    return "unscaled";
}

_nodiscard xmesh::scale::Source xmesh::scale::source_named(std::string_view name)
{
    for (const auto &[value, known]: SOURCES)
        if (known == name) return value;
    return xmesh::scale::Source::None;
}

_nodiscard xmesh::scale::Reference xmesh::scale::reference_named(std::string_view name)
{
    if (name == "card") return {"card", 0.08560, 0.05398};
    if (name == "a4") return {"a4", 0.297, 0.210};
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "reference: card or a4, not " + std::string(name));
}

_nodiscard std::optional<xmesh::scale::Estimate> xmesh::scale::from_segments(std::span<const xmesh::scale::Segment> segments)
{
    xmesh::scale::Estimate estimate;
    double product = 0;
    double square = 0;

    for (const xmesh::scale::Segment& segment: segments) {
        const double model = (segment.b - segment.a).length();

        if (!(model > 0) || !(segment.length > 0)) continue;
        product += model * segment.length;
        square += model * model;
        ++estimate.measures;
    }
    if (estimate.measures == 0) return std::nullopt;
    estimate.source = xmesh::scale::Source::Distance;
    estimate.factor = product / square;
    for (const xmesh::scale::Segment& segment: segments) {
        const double model = (segment.b - segment.a).length();

        if (model > 0 && segment.length > 0) estimate.residual = std::max(estimate.residual, std::abs(estimate.factor * model - segment.length));
    }
    return estimate;
}

_nodiscard std::vector<xmesh::scale::Segment> xmesh::scale::reference_segments(std::span<const xmesh::geometry::Vec3> corners,
    const xmesh::scale::Reference& reference)
{
    std::vector<xmesh::scale::Segment> segments;

    if (corners.size() != 4)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "the 4 corners of the object are needed");

    const double first = (corners[1] - corners[0]).length() + (corners[3] - corners[2]).length();
    const double second = (corners[2] - corners[1]).length() + (corners[0] - corners[3]).length();

    for (std::size_t i = 0; i < 4; ++i) {
        const bool longer = (i % 2 == 0) == (first >= second);
        segments.push_back({corners[i], corners[(i + 1) % 4], longer ? reference.width : reference.height});
    }
    return segments;
}

_nodiscard std::optional<std::pair<xmesh::geometry::Similarity, xmesh::scale::Estimate>> xmesh::scale::from_poses(
    const std::vector<xmesh::recon::View>& views, const std::map<std::string, xmesh::geometry::Vec3>& poses)
{
    std::vector<xmesh::geometry::Vec3> from;
    std::vector<xmesh::geometry::Vec3> to;
    xmesh::scale::Estimate estimate;

    for (const xmesh::recon::View& view: views) {
        if (!poses.contains(view.name)) continue;
        from.push_back(view.centre());
        to.push_back(poses.at(view.name));
    }
    if (from.size() < 3) return std::nullopt;

    const std::optional<xmesh::geometry::Similarity> similarity = xmesh::geometry::align(from, to);
    if (!similarity || !(similarity->scale > 0)) return std::nullopt;

    std::vector<double> errors;

    for (std::size_t i = 0; i < from.size(); ++i)
        errors.push_back((similarity->apply(from[i]) - to[i]).length());
    std::sort(errors.begin(), errors.end());
    estimate.source = xmesh::scale::Source::Poses;
    estimate.factor = similarity->scale;
    estimate.residual = errors[errors.size() * 9 / 10]; // a few lost trackings do not tell the accuracy
    estimate.measures = from.size();
    return std::make_pair(*similarity, estimate);
}

_nodiscard xmesh::geometry::Similarity xmesh::scale::upright(const std::vector<xmesh::recon::View>& views)
{
    xmesh::geometry::Similarity result;
    xmesh::geometry::Vec3 up;

    for (const xmesh::recon::View& view: views)
        up = up - transposed(view.rotation) * xmesh::geometry::Vec3{0, 1, 0}; // y goes down in the camera
    // The directions cancel each other (flat shots from above turning around): nothing to deduce
    if (views.empty() || up.length() < 0.2 * static_cast<double>(views.size())) return result;
    result.rotation = xmesh::geometry::rotation_between(normalized(up), {0, 1, 0});
    return result;
}
