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
##  @file node.hpp

File Description:
##  The compute node shown in a terminal: pairing code, QR, jobs and approvals
\**************************************************************/

#ifndef XMESH_TTY_NODE_H
    #define XMESH_TTY_NODE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #include "../../core/project/Context.hpp" // xmesh::project::Context
    #include "../../core/compute/Node.hpp"    // xmesh::compute::NodeOptions

namespace xmesh::ui { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// Serves until Ctrl+C. Throws SocketInit: port taken
int run_node(const xmesh::project::Context& context, const xmesh::compute::NodeOptions& options);

} // namespace end

#endif /* XMESH_TTY_NODE_H */
