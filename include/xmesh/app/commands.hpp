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
##  @file commands.hpp

File Description:
##  Commands of the command line
\**************************************************************/

#ifndef XMESH_COMMANDS_H
    #define XMESH_COMMANDS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../core/project/Context.hpp"  // xmesh::project::Context
    #include "x/app/doctor/Doctor.hpp"      // x::app::Finding
    #include "options.hpp"                  // xmesh::app::Options
    #include <vector>                       // std::vector

namespace xmesh::app { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::vector<x::app::Finding> diagnose(const xmesh::project::Context& context); // of --doctor
// Returns the exit code. Errors are thrown
_nodiscard int execute(const xmesh::app::Options& options, xmesh::project::Context& context);

} // namespace end

#endif /* XMESH_COMMANDS_H */
