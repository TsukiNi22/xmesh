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
##  @file openmvs.cpp

File Description:
##  OpenMVS: dense cloud, mesh and texture, run as separate AGPL programs and never linked
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/recon/engines.hpp"

namespace {

class OpenMvs final: public xmesh::recon::IEngine {
    private:
        xmesh::recon::Toolbox _tools;
    public:
        // ------------ Function ---------- //
        _nodiscard inline std::string_view name(void) const override                                        {return "openmvs";};
        _nodiscard inline xmesh::recon::Role role(void) const override                                      {return xmesh::recon::Role::Surface;};
        _nodiscard inline std::vector<std::string> programs(void) const override                            {return {"InterfaceCOLMAP", "DensifyPointCloud", "ReconstructMesh", "RefineMesh", "TextureMesh"};};
        _nodiscard inline std::filesystem::path result(const xmesh::recon::Workspace& space) const override {return space.mvs() / "textured.ply";};
        _nodiscard std::vector<xmesh::recon::Step> plan(const xmesh::recon::Workspace& space, const xmesh::recon::Options& options) const override;

        // ---------- Constructor --------- //
        explicit OpenMvs(const xmesh::recon::Toolbox& tools): _tools{tools} { /* Nothing */ };
};

} // namespace

_nodiscard std::vector<xmesh::recon::Step> OpenMvs::plan(const xmesh::recon::Workspace& space, const xmesh::recon::Options& options) const
{
    const std::filesystem::path mvs = space.mvs();
    const std::string folder = mvs.string();
    const std::string scene = (mvs / "scene.mvs").string();
    const std::string dense = (mvs / "scene_dense.mvs").string();
    const std::filesystem::path mesh = mvs / "scene_dense_mesh.ply";
    const std::filesystem::path refined = mvs / "scene_refined.ply";
    const bool refine = options.quality == xmesh::recon::Quality::High;
    std::vector<std::string> densify = {scene, "-w", folder, "--max-resolution", std::to_string(xmesh::recon::image_size(options))};

    if (!options.gpu) densify.insert(densify.end(), {"--cuda-device", "-2"});

    std::vector<xmesh::recon::Step> steps = {
        {"openmvs-convert", this->_tools.program("InterfaceCOLMAP"),
            {"-i", space.dense().string(), "-o", scene, "--image-folder", (space.dense() / "images").string(), "-w", folder},
            mvs / "scene.mvs", {mvs}, {}},
        {"openmvs-densify", this->_tools.program("DensifyPointCloud"), densify, mvs / "scene_dense.mvs", {}, {}},
        {"openmvs-mesh", this->_tools.program("ReconstructMesh"), {dense, "-w", folder}, mesh, {}, {}},
    };

    if (refine) {
        steps.push_back({"openmvs-refine", this->_tools.program("RefineMesh"),
            {dense, "-m", mesh.string(), "-o", (mvs / "scene_refined.mvs").string(), "-w", folder}, refined, {}, {}});
    }
    steps.push_back({"openmvs-texture", this->_tools.program("TextureMesh"),
        {dense, "-m", (refine ? refined : mesh).string(), "-o", (mvs / "textured.mvs").string(), "-w", folder, "--export-type", "ply"},
        this->result(space), {}, {}});
    return steps;
}

_nodiscard std::unique_ptr<xmesh::recon::IEngine> xmesh::recon::make_openmvs(const xmesh::recon::Toolbox& tools) // xstyle: ignore CPP-SINGLE-STATEMENT (the class is private to this file)
{
    return std::make_unique<OpenMvs>(tools);
}
