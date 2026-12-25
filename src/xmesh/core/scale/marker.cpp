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
##  @file marker.cpp

File Description:
##  Triangulate the corners of the printed markers seen on the photos
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/vision/vision.hpp"
#include "xmesh/core/scale/limits.hpp"
#include "xmesh/core/scale/scale.hpp"
#include <algorithm>
#include <format>
#include <limits>
#include <cmath>

using Corners = std::array<std::optional<xmesh::geometry::Vec3>, 4>;

static Corners triangulated(const std::vector<xmesh::scale::Sighting>& photos)
{
    Corners corners;

    for (std::size_t c = 0; c < 4; ++c) {
        std::vector<xmesh::recon::Sight> sights;

        for (const xmesh::scale::Sighting& photo: photos)
            sights.push_back({photo.view, photo.corners[c]});
        corners[c] = xmesh::recon::triangulate(sights);
    }
    return corners;
}

// Largest gap in pixels between the corners seen on a photo and the points brought back on it
static double misfit(const xmesh::scale::Sighting& photo, const Corners& corners)
{
    const xmesh::recon::View& view = *photo.view;
    double worst = 0.0;

    for (std::size_t c = 0; c < 4; ++c) {
        if (!corners[c]) return std::numeric_limits<double>::infinity();

        const xmesh::geometry::Vec3 p = view.rotation * *corners[c] + view.translation;

        if (!(p.z > 0)) return std::numeric_limits<double>::infinity(); // behind the camera
        worst = std::max(worst, std::hypot(view.fx * p.x / p.z + view.cx - photo.corners[c][0], view.fy * p.y / p.z + view.cy - photo.corners[c][1]));
    }
    return worst;
}

// Middle width of the marker on the photos, pixels
static double width(const std::vector<xmesh::scale::Sighting>& photos)
{
    std::vector<double> widths;

    for (const xmesh::scale::Sighting& photo: photos) {
        double around = 0.0;

        for (std::size_t c = 0; c < 4; ++c)
            around += std::hypot(photo.corners[(c + 1) % 4][0] - photo.corners[c][0], photo.corners[(c + 1) % 4][1] - photo.corners[c][1]);
        widths.push_back(around / 4);
    }
    std::sort(widths.begin(), widths.end());
    return widths[widths.size() / 2];
}

_nodiscard xmesh::scale::MarkerSides xmesh::scale::marker_sides(const std::map<int, std::vector<xmesh::scale::Sighting>>& seen, const double size)
{
    xmesh::scale::MarkerSides sides;

    for (const auto &[id, photos]: seen) {
        std::vector<xmesh::scale::Sighting> kept = photos;
        Corners corners = triangulated(kept);

        // The worst photo goes first: it pulls the points away from the others
        while (kept.size() > 1) {
            const auto worst = std::max_element(kept.begin(), kept.end(), [&corners](const xmesh::scale::Sighting& a, const xmesh::scale::Sighting& b) {
                return misfit(a, corners) < misfit(b, corners);
            });

            if (!(misfit(*worst, corners) > xmesh::scale::MARKER_REPROJECTION)) break;
            (void)kept.erase(worst);
            corners = triangulated(kept);
        }
        if (kept.size() < xmesh::scale::MARKER_VIEWS) {
            // One photo only: a false reading as often as a marker
            if (photos.size() > 1)
                sides.warnings.push_back(std::format("marker {} seen well on {} of {} photos, {} needed: not used, take more sharp photos of it",
                    id, kept.size(), photos.size(), xmesh::scale::MARKER_VIEWS));
            continue;
        }

        std::vector<double> lengths;

        for (std::size_t c = 0; c < 4; ++c) {
            if (!corners[c] || !corners[(c + 1) % 4]) continue;
            sides.segments.push_back({*corners[c], *corners[(c + 1) % 4], size});
            lengths.push_back((*corners[(c + 1) % 4] - *corners[c]).length());
        }
        if (lengths.size() < 4) continue;

        const auto [low, high] = std::minmax_element(lengths.begin(), lengths.end());
        const double mean = (lengths[0] + lengths[1] + lengths[2] + lengths[3]) / 4;
        const double spread = (*high - *low) / mean;
        const double pixels = width(kept);

        if (spread > xmesh::scale::MARKER_SIDES)
            sides.warnings.push_back(std::format("the sides of marker {} differ by {:.1f} %, over {:.0f} %: print it flat and take more photos of it",
                id, spread * 100, xmesh::scale::MARKER_SIDES * 100));
        if (pixels < xmesh::scale::MARKER_PIXELS)
            sides.warnings.push_back(std::format("marker {} is {:.0f} px wide on the photos, under {:.0f} px: take closer photos or print it larger",
                id, pixels, xmesh::scale::MARKER_PIXELS));
    }
    return sides;
}

_nodiscard xmesh::scale::MarkerSides xmesh::scale::marker_segments(const std::vector<xmesh::recon::View>& views,
    const std::filesystem::path& images, const double size, const xmesh::scale::Progress& progress, const std::stop_token& stop)
{
    std::map<int, std::vector<xmesh::scale::Sighting>> seen;

    for (std::size_t i = 0; i < views.size(); ++i) {
        const xmesh::recon::View& view = views[i];

        if (stop.stop_requested()) return {};
        if (progress) progress(i, views.size());
        for (const xmesh::vision::Marker& marker: xmesh::vision::find_markers(images / view.name))
            seen[marker.id].push_back({&view, marker.corners});
    }
    return xmesh::scale::marker_sides(seen, size);
}
