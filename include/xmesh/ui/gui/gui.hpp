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
##  @file gui.hpp

File Description:
##  Graphical interface (Qt), absent from a build without Qt
\**************************************************************/

#ifndef XMESH_GUI_H
    #define XMESH_GUI_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                // _nodiscard
    #include "../../core/project/Context.hpp" // xmesh::project::Context
    #include <string>                         // std::string

namespace xmesh::ui { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard bool gui_available(void); // built with Qt and a display to show it on
// Throws InvalidAction: built without Qt
int run_gui(xmesh::project::Context& context, const std::string& project);

} // namespace end

#endif /* XMESH_GUI_H */
