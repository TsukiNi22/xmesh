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
##  @file build.hpp

File Description:
##  Rebuild the model of a project: plan of the engines, run, orientation and scale
\**************************************************************/

#ifndef XMESH_BUILD_H
    #define XMESH_BUILD_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>       // _nodiscard
    #include "../recon/Pipeline.hpp" // xmesh::recon::Runner, Output
    #include "../scale/scale.hpp"    // xmesh::scale::Progress
    #include "settings.hpp"          // xmesh::project::Settings
    #include "Project.hpp"           // xmesh::project::Project
    #include <filesystem>            // std::filesystem::path
    #include <stop_token>            // std::stop_token
    #include <memory>                // std::unique_ptr
    #include <vector>                // std::vector
    #include <string>                // std::string

namespace xmesh::project { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard xmesh::recon::Toolbox toolbox(const xmesh::project::Settings& settings);

// false: cancelled, a next call goes on from the last finished step.
// Throws Empty: under 3 photos. Throws InvalidArgument, Process, Crashed, Codec
bool build_model(xmesh::project::Project& project, const xmesh::project::Settings& settings, x::app::JobControl& control,
    const xmesh::recon::Output& log, const xmesh::recon::Runner& runner = xmesh::recon::run_program);

// Gaussian splats from the cameras of the built model. false: cancelled.
// Throws InvalidAction: the model is not built, or its engine has its own cameras. Throws Process, Crashed, Codec
bool build_splats(xmesh::project::Project& project, const xmesh::project::Settings& settings, x::app::JobControl& control,
    const xmesh::recon::Output& log, const xmesh::recon::Runner& runner = xmesh::recon::run_program);
// Orientation and automatic scale (the announced printed marker, else the positions of the phone) from the
// cameras of the model. false: stopped while the markers were read, the scale is without them
bool orient(xmesh::project::Project& project, const xmesh::scale::Progress& progress = {}, const std::stop_token& stop = {});
// Side of the printed markers of the scene, kept with the capture and read at the next build.
// Throws InvalidArgument: not above 0. Throws InvalidAction: built without OpenCV
void declare_marker(xmesh::project::Project& project, const double millimetres);
// declare_marker(), and on a built model the markers are read now: the scale changes only when they are found.
// false: stopped. Throws as declare_marker(). Throws InvalidAction: "marker not found in the photos", or a model of
// an engine with its own cameras
bool set_marker(xmesh::project::Project& project, const double millimetres, const xmesh::scale::Progress& progress = {},
    const std::stop_token& stop = {});
// set_marker() as a job: reading the photos takes about a second each, never on the thread of an interface
_nodiscard std::unique_ptr<x::app::Job> make_marker_job(const std::filesystem::path& folder, const double millimetres,
    x::app::JobListener listener = {});
// build_model() as a job with a checkpoint, the engines written in the build.log of the project.
// `extra` also receives what they print
_nodiscard std::unique_ptr<x::app::Job> make_build_job(const std::filesystem::path& folder, const xmesh::project::Settings& settings,
    x::app::JobListener listener = {}, xmesh::recon::Output extra = {});
// build_splats() the same way, with a checkpoint of its own
_nodiscard std::unique_ptr<x::app::Job> make_splat_job(const std::filesystem::path& folder, const xmesh::project::Settings& settings,
    x::app::JobListener listener = {}, xmesh::recon::Output extra = {});

} // namespace end

#endif /* XMESH_BUILD_H */
