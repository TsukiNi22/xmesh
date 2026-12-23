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
##  @file alicevision.cpp

File Description:
##  AliceVision (MPL 2.0): the whole chain of Meshroom, the fallback without AGPL
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/recon/engines.hpp"

namespace {

class AliceVision final: public xmesh::recon::IEngine {
    private:
        xmesh::recon::Toolbox _tools;
    public:
        // ------------ Function ---------- //
        _nodiscard inline std::string_view name(void) const override                                        {return "alicevision";};
        _nodiscard inline xmesh::recon::Role role(void) const override                                      {return xmesh::recon::Role::Full;};
        _nodiscard inline std::vector<std::string> programs(void) const override                            {return {"meshroom_batch"};};
        _nodiscard inline std::filesystem::path result(const xmesh::recon::Workspace& space) const override {return space.work / "meshroom" / "texturedMesh.obj";};
        _nodiscard std::vector<xmesh::recon::Step> plan(const xmesh::recon::Workspace& space, const xmesh::recon::Options& options) const override;

        // ---------- Constructor --------- //
        explicit AliceVision(const xmesh::recon::Toolbox& tools): _tools{tools} { /* Nothing */ };
};

} // namespace

_nodiscard std::vector<xmesh::recon::Step> AliceVision::plan(const xmesh::recon::Workspace& space, _unused const xmesh::recon::Options& options) const
{
    const std::filesystem::path output = space.work / "meshroom";

    return {{"alicevision", this->_tools.program("meshroom_batch"),
        {"--input", (space.painted.empty() ? space.images : space.painted).string(), "--output", output.string(), "--cache", (space.work / "meshroom-cache").string()},
        this->result(space), {output}, {}}};
}

_nodiscard std::unique_ptr<xmesh::recon::IEngine> xmesh::recon::make_alicevision(const xmesh::recon::Toolbox& tools) // xstyle: ignore CPP-SINGLE-STATEMENT (the class is private to this file)
{
    return std::make_unique<AliceVision>(tools);
}
