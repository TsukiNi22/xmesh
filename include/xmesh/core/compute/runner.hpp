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
##  @file runner.hpp

File Description:
##  The build of a received capture on this machine: a project, its model, a GLB to give back
\**************************************************************/

#ifndef XMESH_RUNNER_H
    #define XMESH_RUNNER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../project/Context.hpp"   // xmesh::project::Context
    #include "JobQueue.hpp"             // xmesh::compute::Builder

namespace xmesh::compute { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// The projects of the jobs are made in the projects folder of this machine, with its settings
_nodiscard xmesh::compute::Builder make_builder(xmesh::project::Context context);

} // namespace end

#endif /* XMESH_RUNNER_H */
