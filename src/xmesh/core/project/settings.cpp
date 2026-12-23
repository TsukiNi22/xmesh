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
##  @file settings.cpp

File Description:
##  Keys and limits of the settings
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/project/settings.hpp"
#include "xmesh/core/project/Context.hpp"
#include "x/app/settings/Document.hpp"

_nodiscard const x::app::Schema<xmesh::project::Settings>& xmesh::project::settings_schema(void)
{
    using Settings = xmesh::project::Settings;
    static const x::app::Schema<Settings> schema = x::app::Schema<Settings>()
        .field("rebuild.engine", &Settings::engine, x::app::one_of<std::string>({"openmvs", "colmap-dense", "alicevision"}))
        .field("rebuild.quality", &Settings::quality, x::app::one_of<std::string>({"preview", "normal", "high"}))
        .field("rebuild.gpu", &Settings::gpu)
        .field("rebuild.max_image_size", &Settings::maxImageSize)
        .field("rebuild.splat_steps", &Settings::splatSteps, x::app::clamp<std::size_t>(1000, 200000))
        .field("programs.colmap", &Settings::colmap)
        .field("programs.openmvs", &Settings::openmvs)
        .field("programs.meshroom", &Settings::meshroom)
        .field("programs.brush", &Settings::brush)
        .field("programs.ffmpeg", &Settings::ffmpeg)
        .field("programs.brush_arguments", &Settings::splatArguments)
        .field("files.projects", &Settings::projects)
        .field("files.unit", &Settings::unit, x::app::one_of<std::string>({"", "m", "cm", "mm"}))
        .field("interface.language", &Settings::language, x::app::one_of<std::string>({"auto", "en", "fr"}))
        .field("interface.theme", &Settings::theme, x::app::one_of<std::string>({"auto", "light", "dark"}))
        .field("capture.camera", &Settings::cameraDevice)
        .field("link.port", &Settings::linkPort, x::app::clamp<int>(1024, 65535));

    return schema;
}

_nodiscard xmesh::project::Settings xmesh::project::load_settings(const std::filesystem::path& file)
{
    x::app::Document document(file);
    xmesh::project::Settings settings;

    if (document.load()) xmesh::project::settings_schema().read(document.values(), settings);
    return settings;
}

void xmesh::project::save_settings(const xmesh::project::Settings& settings, const std::filesystem::path& file)
{
    x::app::Document document(file);

    (void)document.load(); // the unknown keys and the comments stay
    xmesh::project::settings_schema().write(settings, document.values());
    document.save();
}

_nodiscard xmesh::project::Context xmesh::project::load_context(void)
{
    xmesh::project::Context context;

    context.settings = xmesh::project::load_settings(context.settingsFile());
    return context;
}
