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
##  @file tty.hpp

File Description:
##  Terminal interface: menu of the projects, progress of the jobs
\**************************************************************/

#ifndef XMESH_TTY_H
    #define XMESH_TTY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "../../core/project/Context.hpp"   // xmesh::project::Context
    #include "../../core/project/Project.hpp"   // xmesh::project::Project
    #include <cstddef>                          // std::size_t
    #include <string>                           // std::string

namespace xmesh::ui { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Rebuilds with the progress on the terminal, Ctrl+C stops (a next call resumes). true: built
_nodiscard bool run_build(const xmesh::project::Context& context, const xmesh::project::Project& project,
    const xmesh::project::Settings& settings);
_nodiscard bool run_splats(const xmesh::project::Context& context, const xmesh::project::Project& project,
    const xmesh::project::Settings& settings);
// Markers of the scene read in the photos, the scale follows. false: stopped or failed
_nodiscard bool run_marker(const xmesh::project::Project& project, const double millimetres);
// Takes photos with a camera ("" : the one of the settings, else the first), saying it records. Returns the number
std::size_t run_capture(const xmesh::project::Context& context, const xmesh::project::Project& project, const std::string& device,
    const double interval, const std::size_t count);
// The menu, until quit or end of input
int run_tty(xmesh::project::Context& context);

} // namespace end

#endif /* XMESH_TTY_H */
