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
##  Build without Qt
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/ui/gui/gui.hpp"

_nodiscard bool xmesh::ui::gui_available(void) // xstyle: ignore CPP-SINGLE-STATEMENT (variant of this build)
{
    return false;
}

int xmesh::ui::run_gui(_unused xmesh::project::Context& context, _unused const std::string& project)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
        "xmesh is built without the graphical interface: use --tty or --web");
}
