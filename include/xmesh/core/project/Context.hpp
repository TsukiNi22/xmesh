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
##  @file Context.hpp

File Description:
##  What every interface starts from: folders of the application and settings
\**************************************************************/

#ifndef XMESH_CONTEXT_H
    #define XMESH_CONTEXT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "settings.hpp"     // xmesh::project::Settings, x::app::Paths
    #include <filesystem>       // std::filesystem::path
    #include <string>           // std::string

namespace xmesh::project { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Context {
    x::app::Paths paths{"xmesh"};
    xmesh::project::Settings settings;

    _nodiscard inline std::filesystem::path root(void) const         {return xmesh::project::projects_folder(this->settings, this->paths);};
    _nodiscard inline std::filesystem::path settingsFile(void) const {return xmesh::project::settings_file(this->paths);};
    _nodiscard inline std::string ffmpeg(void) const                 {return this->settings.ffmpeg.empty() ? "ffmpeg" : this->settings.ffmpeg;};
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Throws Parser: the settings file is damaged
_nodiscard xmesh::project::Context load_context(void);

} // namespace end

#endif /* XMESH_CONTEXT_H */
