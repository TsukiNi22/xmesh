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
##  @file engines.hpp

File Description:
##  The engines of xmesh, by name: a no-go of the spike changes this folder only
\**************************************************************/

#ifndef XMESH_ENGINES_H
    #define XMESH_ENGINES_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "Engine.hpp"       // xmesh::recon::IEngine, Toolbox, Options
    #include <string_view>      // std::string_view
    #include <cstddef>          // std::size_t
    #include <memory>           // std::unique_ptr

namespace xmesh::recon { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Longest side of the dense images: the one asked, else the cap of the quality
_nodiscard std::size_t image_size(const xmesh::recon::Options& options);
_nodiscard std::string_view quality_name(const xmesh::recon::Quality quality);
// Throws InvalidArgument: not "preview", "normal" or "high"
_nodiscard xmesh::recon::Quality quality_named(std::string_view name);

// "colmap" (poses), "openmvs", "colmap-dense", "alicevision", "brush" (splats). Throws InvalidArgument: unknown name
_nodiscard std::unique_ptr<xmesh::recon::IEngine> make_engine(std::string_view name, const xmesh::recon::Toolbox& tools);

_nodiscard std::unique_ptr<xmesh::recon::IEngine> make_colmap_poses(const xmesh::recon::Toolbox& tools);
_nodiscard std::unique_ptr<xmesh::recon::IEngine> make_colmap_dense(const xmesh::recon::Toolbox& tools);
_nodiscard std::unique_ptr<xmesh::recon::IEngine> make_openmvs(const xmesh::recon::Toolbox& tools);
_nodiscard std::unique_ptr<xmesh::recon::IEngine> make_alicevision(const xmesh::recon::Toolbox& tools);
_nodiscard std::unique_ptr<xmesh::recon::IEngine> make_brush(const xmesh::recon::Toolbox& tools);

// COLMAP writes one model per part it could not connect (0, 1...): the largest becomes 0
void keep_largest_model(const std::filesystem::path& sparse);

} // namespace end

#endif /* XMESH_ENGINES_H */
