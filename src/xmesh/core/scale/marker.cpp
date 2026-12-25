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
#include "xmesh/core/scale/scale.hpp"

_nodiscard std::vector<xmesh::scale::Segment> xmesh::scale::marker_segments(const std::vector<xmesh::recon::View>& views,
    const std::filesystem::path& images, const double size, const xmesh::scale::Progress& progress, const std::stop_token& stop)
{
    std::map<int, std::array<std::vector<xmesh::recon::Sight>, 4>> seen; // <marker id, sights of each corner>
    std::vector<xmesh::scale::Segment> segments;

    for (std::size_t i = 0; i < views.size(); ++i) {
        const xmesh::recon::View& view = views[i];

        if (stop.stop_requested()) return {};
        if (progress) progress(i, views.size());
        for (const xmesh::vision::Marker& marker: xmesh::vision::find_markers(images / view.name)) {
            for (std::size_t c = 0; c < 4; ++c)
                seen[marker.id][c].push_back({&view, marker.corners[c]});
        }
    }
    for (const auto &[_, sights]: seen) {
        std::array<std::optional<xmesh::geometry::Vec3>, 4> corners;

        for (std::size_t c = 0; c < 4; ++c)
            corners[c] = xmesh::recon::triangulate(sights[c]);
        for (std::size_t c = 0; c < 4; ++c)
            if (corners[c] && corners[(c + 1) % 4]) segments.push_back({*corners[c], *corners[(c + 1) % 4], size});
    }
    return segments;
}
