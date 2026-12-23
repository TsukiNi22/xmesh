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
##  @file Pipeline.hpp

File Description:
##  Run the steps of the engines: resume, cancel, log
\**************************************************************/

#ifndef XMESH_PIPELINE_H
    #define XMESH_PIPELINE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>   // _nodiscard
    #include "x/app/job/Job.hpp" // x::app::JobControl
    #include "Engine.hpp"        // xmesh::recon::Step, Toolbox
    #include <string_view>       // std::string_view
    #include <functional>        // std::function
    #include <stop_token>        // std::stop_token
    #include <string>            // std::string
    #include <vector>            // std::vector
    #include <map>               // std::map

namespace xmesh::recon { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Output = std::function<void(std::string_view)>; // what a program prints, as it comes
// Runs the program of a step and returns its exit code. The tests give their own
using Runner = std::function<int(const xmesh::recon::Step&, const std::stop_token&, const xmesh::recon::Output&)>;

//----------------------------------------------------------------//
/* PROTOTYPE */

// Throws Process: the program is not installed
_nodiscard int run_program(const xmesh::recon::Step& step, const std::stop_token& stop, const xmesh::recon::Output& output);

// The steps already done with the same command and inputs are skipped, until the first one to run.
// `inputs` tells what the steps read: another value starts over. Returns false when cancelled.
// Throws Process: a step failed (its last words in the info). Throws Crashed: it left no result
bool run_steps(const std::vector<xmesh::recon::Step>& steps, std::string_view inputs, x::app::JobControl& control,
    const xmesh::recon::Output& log, const xmesh::recon::Runner& runner = xmesh::recon::run_program);

// The programs of the settings, else the ones of the PATH; asks COLMAP which option names it takes
_nodiscard xmesh::recon::Toolbox make_toolbox(const std::map<std::string, std::string>& configured,
    const std::vector<std::string>& splatArguments);

} // namespace end

#endif /* XMESH_PIPELINE_H */
