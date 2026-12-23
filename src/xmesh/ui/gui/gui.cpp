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
##  @file gui.cpp

File Description:
##  Qt application: surface format, theme, keyboard, window
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/ui/gui/MainWindow.hpp"
#include "x/ui/widgets/keyboard.hpp"
#include "xmesh/ui/gui/gui.hpp"
#include "x/ui/theme/Theme.hpp"
#include <QSurfaceFormat>
#include <QApplication>
#include <cstdlib>

_nodiscard bool xmesh::ui::gui_available(void)
{
    #if defined(_WIN32)
        return true;
    #else
        return std::getenv("DISPLAY") != nullptr || std::getenv("WAYLAND_DISPLAY") != nullptr;
    #endif
}

int xmesh::ui::run_gui(xmesh::project::Context& context, const std::string& project)
{
    static char name[] = "xmesh";
    static char* arguments[] = {name, nullptr};
    int count = 1;
    QSurfaceFormat format;

    // Asked before the application: every view gets it
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setDepthBufferSize(24);
    format.setSamples(4);
    QSurfaceFormat::setDefaultFormat(format);

    QApplication app(count, arguments);

    QApplication::setApplicationName("xmesh");
    QApplication::setDesktopFileName("xmesh");
    x::ui::Theme::apply(app, x::design::parse_mode(context.settings.theme));
    x::ui::install_keyboard(app);

    xmesh::ui::MainWindow window(context, project);

    window.show();
    return QApplication::exec();
}
