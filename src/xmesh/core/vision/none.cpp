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
##  @file none.cpp

File Description:
##  Vision of a build without OpenCV: nothing is measured, the rest says why
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/vision/vision.hpp"

[[noreturn]] static void missing(void)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "this build has no OpenCV: no markers, no masks");
}

_nodiscard bool xmesh::vision::available(void) // xstyle: ignore CPP-SINGLE-STATEMENT (variant of this build)
{
    return false;
}

_nodiscard std::optional<double> xmesh::vision::sharpness(const std::filesystem::path&) // xstyle: ignore CPP-SINGLE-STATEMENT (variant of this build)
{
    return std::nullopt;
}

_nodiscard std::vector<xmesh::vision::Marker> xmesh::vision::find_markers(const std::filesystem::path&)
{
    return {};
}

_nodiscard std::string xmesh::vision::marker_svg(const int, const double) // xstyle: ignore CPP-SINGLE-STATEMENT (variant of this build)
{
    missing();
}

void xmesh::vision::write_mask(const std::filesystem::path&, const std::filesystem::path&, const std::filesystem::path&) // xstyle: ignore CPP-SINGLE-STATEMENT (variant of this build)
{
    missing();
}

void xmesh::vision::paint_masked(const std::filesystem::path&, const std::filesystem::path&, const std::filesystem::path&) // xstyle: ignore CPP-SINGLE-STATEMENT (variant of this build)
{
    missing();
}
