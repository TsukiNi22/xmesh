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
#include "xmesh/core/scale/limits.hpp"
#include "xmesh/core/scale/scale.hpp"
#include <algorithm>
#include <format>
#include <random>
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

// Gap between each position and its place given by the fit, metres
static std::vector<double> gaps(const xmesh::geometry::Similarity& fit, const std::vector<xmesh::geometry::Vec3>& from,
    const std::vector<xmesh::geometry::Vec3>& to)
{
    std::vector<double> result;

    for (std::size_t i = 0; i < from.size(); ++i)
        result.push_back((fit.apply(from[i]) - to[i]).length());
    return result;
}

// Positions that agree with each other: the fit of 3 of them with the lowest middle gap (least median of
// squares, same result for the same positions) tells which ones are far off. All of them when they are few
static std::vector<std::size_t> agreeing(const std::vector<xmesh::geometry::Vec3>& from, const std::vector<xmesh::geometry::Vec3>& to)
{
    std::vector<std::size_t> all;
    std::optional<xmesh::geometry::Similarity> best;
    double middle = 0.0;
    std::mt19937 random(1);

    for (std::size_t i = 0; i < from.size(); ++i)
        all.push_back(i);
    if (from.size() < xmesh::scale::POSES_ROBUST) return all;
    for (int round = 0; round < 500; ++round) {
        const std::array<std::size_t, 3> picked = {random() % from.size(), random() % from.size(), random() % from.size()};

        if (picked[0] == picked[1] || picked[1] == picked[2] || picked[0] == picked[2]) continue;

        const std::array<xmesh::geometry::Vec3, 3> a = {from[picked[0]], from[picked[1]], from[picked[2]]};
        const std::array<xmesh::geometry::Vec3, 3> b = {to[picked[0]], to[picked[1]], to[picked[2]]};
        const std::optional<xmesh::geometry::Similarity> fit = xmesh::geometry::align(a, b);

        if (!fit || !(fit->scale > 0)) continue;

        std::vector<double> errors = gaps(*fit, from, to);

        std::sort(errors.begin(), errors.end());
        if (!best || errors[errors.size() / 2] < middle) {
            best = fit;
            middle = errors[errors.size() / 2];
        }
    }
    if (!best) return all;

    const std::vector<double> errors = gaps(*best, from, to);
    const double limit = std::max(xmesh::scale::POSES_OUTLIER * middle, xmesh::scale::POSES_OUTLIER_FLOOR);
    std::vector<std::size_t> kept;

    for (std::size_t i = 0; i < errors.size(); ++i)
        if (errors[i] <= limit) kept.push_back(i);
    return kept.size() < 3 ? all : kept;
}

static std::vector<std::string> pose_warnings(const std::vector<xmesh::geometry::Vec3>& used, const std::size_t matched)
{
    std::vector<std::string> warnings;
    const double left = static_cast<double>(matched - used.size()) / static_cast<double>(matched);
    double spread = 0.0;

    for (const xmesh::geometry::Vec3& a: used)
        for (const xmesh::geometry::Vec3& b: used)
            spread = std::max(spread, (a - b).length());
    if (left > xmesh::scale::POSES_LEFT_OUT)
        warnings.push_back(std::format("{} of {} phone positions left out ({:.0f} %, over {:.0f} %): the tracking jumped, check a known length",
            matched - used.size(), matched, left * 100, xmesh::scale::POSES_LEFT_OUT * 100));
    if (used.size() < xmesh::scale::POSES_FEW)
        warnings.push_back(std::format("{} phone positions only, under {}: take more photos or check a known length", used.size(), xmesh::scale::POSES_FEW));
    if (spread < xmesh::scale::POSES_SPREAD)
        warnings.push_back(std::format("the phone moved over {:.2f} m, under {:.2f} m: scale by a marker, an object or a distance",
            spread, xmesh::scale::POSES_SPREAD));
    return warnings;
}

_nodiscard std::optional<xmesh::scale::Estimate> xmesh::scale::from_segments(std::span<const xmesh::scale::Segment> segments,
    const xmesh::scale::Source source)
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
    estimate.source = source;
    estimate.factor = product / square;

    double share = 0.0; // worst gap, of the length given

    for (const xmesh::scale::Segment& segment: segments) {
        const double model = (segment.b - segment.a).length();

        if (!(model > 0) || !(segment.length > 0)) continue;

        const double gap = std::abs(estimate.factor * model - segment.length);

        estimate.residual = std::max(estimate.residual, gap);
        share = std::max(share, gap / segment.length);
    }
    if (share > xmesh::scale::MEASURE_GAP && source == xmesh::scale::Source::Distance)
        estimate.warnings.push_back(std::format("the measures disagree by {:.1f} %, over {:.0f} %: check the lengths and click their ends again",
            share * 100, xmesh::scale::MEASURE_GAP * 100));
    if (share > xmesh::scale::MEASURE_GAP && source == xmesh::scale::Source::Reference)
        estimate.warnings.push_back(std::format("the 4 corners are {:.1f} % off the shape of the object, over {:.0f} %: click where the two edges would meet",
            share * 100, xmesh::scale::MEASURE_GAP * 100));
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

    const std::size_t matched = from.size();
    std::vector<xmesh::geometry::Vec3> used;
    std::vector<xmesh::geometry::Vec3> places;

    for (const std::size_t i: agreeing(from, to)) {
        used.push_back(from[i]);
        places.push_back(to[i]);
    }

    const std::optional<xmesh::geometry::Similarity> similarity = xmesh::geometry::align(used, places);
    if (!similarity || !(similarity->scale > 0)) return std::nullopt;

    std::vector<double> errors = gaps(*similarity, used, places);

    std::sort(errors.begin(), errors.end());
    estimate.source = xmesh::scale::Source::Poses;
    estimate.factor = similarity->scale;
    estimate.residual = errors[errors.size() * 9 / 10]; // a few drifted positions do not tell the accuracy
    estimate.measures = used.size();
    estimate.warnings = pose_warnings(places, matched);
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
