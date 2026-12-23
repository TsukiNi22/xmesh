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
##  @file settings.hpp

File Description:
##  Settings of xmesh, in settings.toml of its configuration folder
\**************************************************************/

#ifndef XMESH_SETTINGS_H
    #define XMESH_SETTINGS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "x/app/settings/Schema.hpp" // x::app::Schema
    #include "x/app/paths/Paths.hpp"     // x::app::Paths
    #include <filesystem>                // std::filesystem::path
    #include <string>                    // std::string
    #include <vector>                    // std::vector

namespace xmesh::project { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Settings {
    /* rebuild */
    std::string engine = "openmvs"; // surface: "openmvs", "colmap-dense" or "alicevision"
    std::string quality = "normal"; // "preview", "normal" or "high"
    bool gpu = true;
    std::size_t maxImageSize = 0; // 0: of the quality
    std::size_t splatSteps = 30000;

    /* programs, empty: looked up in the PATH */
    std::string colmap;
    std::string openmvs; // folder of the OpenMVS programs
    std::string meshroom;
    std::string brush;
    std::string ffmpeg;
    // The program must leave {folder}/splat.ply. Older releases of Brush name the step count --total-steps
    std::vector<std::string> splatArguments = {"{dataset}", "--total-train-iters", "{steps}", "--export-every", "{steps}",
        "--export-path", "{folder}", "--export-name", "splat.ply"};

    /* files and interfaces */
    std::string projects; // empty: the data folder
    std::string unit; // of the exports, empty: of the format
    std::string language = "auto";
    std::string theme = "auto";
    std::string cameraDevice; // of the capture on this computer
    int linkPort = 47290; // of the compute link
};

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard const x::app::Schema<xmesh::project::Settings>& settings_schema(void);
_nodiscard inline std::filesystem::path settings_file(const x::app::Paths& paths) {return paths.config() / "settings.toml";};
// Missing or mistyped keys keep their default. Throws Parser: the file is not valid TOML
_nodiscard xmesh::project::Settings load_settings(const std::filesystem::path& file);
void save_settings(const xmesh::project::Settings& settings, const std::filesystem::path& file);
_nodiscard inline std::filesystem::path projects_folder(const xmesh::project::Settings& settings, const x::app::Paths& paths) {return settings.projects.empty() ? paths.data() / "projects" : std::filesystem::path(settings.projects);};

} // namespace end

#endif /* XMESH_SETTINGS_H */
