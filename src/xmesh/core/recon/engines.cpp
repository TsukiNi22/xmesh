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
##  @file engines.cpp

File Description:
##  Engine names and quality presets
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/recon/engines.hpp"

_nodiscard std::size_t xmesh::recon::image_size(const xmesh::recon::Options& options)
{
    if (options.maxImageSize != 0) return options.maxImageSize;
    switch (options.quality) {
        case xmesh::recon::Quality::Preview: return 1200;
        case xmesh::recon::Quality::Normal:  return 2000;
        case xmesh::recon::Quality::High:    return 3200;
    }
    return 2000;
}

_nodiscard std::string_view xmesh::recon::quality_name(const xmesh::recon::Quality quality)
{
    switch (quality) {
        case xmesh::recon::Quality::Preview: return "preview";
        case xmesh::recon::Quality::Normal:  return "normal";
        case xmesh::recon::Quality::High:    return "high";
    }
    return "normal";
}

_nodiscard xmesh::recon::Quality xmesh::recon::quality_named(std::string_view name)
{
    if (name == "preview") return xmesh::recon::Quality::Preview;
    if (name == "normal") return xmesh::recon::Quality::Normal;
    if (name == "high") return xmesh::recon::Quality::High;
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "quality: preview, normal or high, not " + std::string(name));
}

_nodiscard std::unique_ptr<xmesh::recon::IEngine> xmesh::recon::make_engine(std::string_view name, const xmesh::recon::Toolbox& tools)
{
    if (name == "colmap") return xmesh::recon::make_colmap_poses(tools);
    if (name == "openmvs") return xmesh::recon::make_openmvs(tools);
    if (name == "colmap-dense") return xmesh::recon::make_colmap_dense(tools);
    if (name == "alicevision") return xmesh::recon::make_alicevision(tools);
    if (name == "brush") return xmesh::recon::make_brush(tools);
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "unknown engine: " + std::string(name));
}
