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
##  @file link.hpp

File Description:
##  Commands of the compute link: serve, send, jobs, devices
\**************************************************************/

#ifndef XMESH_LINK_H
    #define XMESH_LINK_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #include "../core/project/Context.hpp" // xmesh::project::Context
    #include "options.hpp"                 // xmesh::app::Options

namespace xmesh::app { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// Each returns the exit code. Errors are thrown
int command_serve(const xmesh::app::Options& options, const xmesh::project::Context& context);
int command_send(const xmesh::app::Options& options, const xmesh::project::Context& context);
int command_jobs(const xmesh::app::Options& options, const xmesh::project::Context& context);
int command_devices(const xmesh::app::Options& options, const xmesh::project::Context& context);

} // namespace end

#endif /* XMESH_LINK_H */
