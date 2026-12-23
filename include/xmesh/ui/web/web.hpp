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
##  @file web.hpp

File Description:
##  Web viewer of this computer: a loopback server and its page
\**************************************************************/

#ifndef XMESH_WEB_H
    #define XMESH_WEB_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #include "../../core/project/Context.hpp" // xmesh::project::Context
    #include <string>                         // std::string

namespace xmesh::ui { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// Serves until Ctrl+C. `project` is opened by the page ("": the list). port 0: any free one. Throws SocketInit
int run_web(xmesh::project::Context& context, const std::string& project, const int port);

} // namespace end

#endif /* XMESH_WEB_H */
