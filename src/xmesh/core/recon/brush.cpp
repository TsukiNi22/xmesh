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
##  @file brush.cpp

File Description:
##  Brush (Apache 2.0): Gaussian splats from the cameras of COLMAP, one program to keep replaceable
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/recon/engines.hpp"

namespace {

class Brush final: public xmesh::recon::IEngine {
    private:
        xmesh::recon::Toolbox _tools;
    public:
        // ------------ Function ---------- //
        _nodiscard inline std::string_view name(void) const override                                        {return "brush";};
        _nodiscard inline xmesh::recon::Role role(void) const override                                      {return xmesh::recon::Role::Splat;};
        _nodiscard inline std::vector<std::string> programs(void) const override                            {return {"brush"};};
        _nodiscard inline std::filesystem::path result(const xmesh::recon::Workspace& space) const override {return space.splat() / "splat.ply";};
        _nodiscard std::vector<xmesh::recon::Step> plan(const xmesh::recon::Workspace& space, const xmesh::recon::Options& options) const override;

        // ---------- Constructor --------- //
        explicit Brush(const xmesh::recon::Toolbox& tools): _tools{tools} { /* Nothing */ };
};

} // namespace

// Every `key` of an argument of the template replaced
static void replace_all(std::string& argument, std::string_view key, const std::string& value)
{
    for (std::size_t at = argument.find(key); at != std::string::npos; at = argument.find(key, at + value.size()))
        argument.replace(at, key.size(), value);
}

_nodiscard std::vector<xmesh::recon::Step> Brush::plan(const xmesh::recon::Workspace& space, const xmesh::recon::Options& options) const
{
    std::vector<std::string> arguments = this->_tools.splatArguments;

    // The undistorted folder of COLMAP is a dataset of its own: images/ and sparse/
    for (std::string& argument: arguments) {
        replace_all(argument, "{dataset}", space.dense().string());
        replace_all(argument, "{folder}", space.splat().string());
        replace_all(argument, "{steps}", std::to_string(options.splatSteps));
    }
    return {{"brush-train", this->_tools.program("brush"), arguments, this->result(space), {space.splat()}, {}}};
}

_nodiscard std::unique_ptr<xmesh::recon::IEngine> xmesh::recon::make_brush(const xmesh::recon::Toolbox& tools) // xstyle: ignore CPP-SINGLE-STATEMENT (the class is private to this file)
{
    return std::make_unique<Brush>(tools);
}
