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
##  @file edit.hpp

File Description:
##  Commands on a built model: masks of the photos, cleanup, merge of a second pass, floor plan, comparison
\**************************************************************/

#ifndef XMESH_APP_EDIT_H
    #define XMESH_APP_EDIT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                // _nodiscard
    #include "../core/project/Context.hpp"    // xmesh::project::Context
    #include "options.hpp"                    // xmesh::app::Options

namespace xmesh::app { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Each returns the exit code. Errors are thrown
_nodiscard int command_masks(const xmesh::app::Options& options, const xmesh::project::Context& context);
_nodiscard int command_clean(const xmesh::app::Options& options, const xmesh::project::Context& context);
_nodiscard int command_merge(const xmesh::app::Options& options, const xmesh::project::Context& context);
_nodiscard int command_plan(const xmesh::app::Options& options, const xmesh::project::Context& context);
_nodiscard int command_compare(const xmesh::app::Options& options, const xmesh::project::Context& context);

} // namespace end

#endif /* XMESH_APP_EDIT_H */
