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
##  @file options.hpp

File Description:
##  Command line of xmesh
\**************************************************************/

#ifndef XMESH_OPTIONS_H
    #define XMESH_OPTIONS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #define _Arguments
    #include <utils/utils.hpp>      // utils::arguments::ArgParser
    #include "x/app/cli/common.hpp" // x::app::Common
    #include <optional>             // std::optional
    #include <cstddef>              // std::size_t
    #include <string>               // std::string
    #include <vector>               // std::vector

namespace xmesh::app { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Options {
    std::string command; // empty: the interface
    std::vector<std::string> targets; // the words after the command
    x::app::Common common;
    /* new, build, scale, export, capture: empty or 0 when not given */
    std::string mode;
    std::string engine;
    std::string quality;
    std::string unit;
    std::string distance;
    std::string reference;
    std::string corners;
    std::string device;
    /* masks, clean, merge, measure */
    std::string background; // photo of the scene without the object
    std::string crop; // "x,y,z:x,y,z"
    std::string points; // merge: of the added pass, measure: the measured ones
    std::string onto; // the same places on the project
    std::string height; // measure: a point above the outline
    std::string cut; // plan: height of the cut
    std::string tolerance; // compare
    std::size_t faces = 0; // 0 = as it is
    bool floor = false;
    bool pieces = false;
    bool holes = false;
    bool smooth = false;
    bool solid = false;
    bool splats = false; // export the splats
    bool reset = false;
    /* serve, send, jobs */
    std::string code; // pairing code of the node
    std::string address; // the node listens on
    std::optional<double> marker; // millimetres
    double interval = 1.0; // seconds
    std::size_t count = 40;
    int port = 0;
    bool noGpu = false;
    bool force = false;
    bool yes = false;
    bool confirm = false; // serve: an untrusted device needs a yes
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard const std::vector<std::string>& command_names(void);
void declare_options(utils::arguments::ArgParser& parser); // flags and help
// Throws InvalidArgument: unknown command. Throws Exit after the help
_nodiscard xmesh::app::Options read_options(const utils::arguments::ArgParser& parser, const int argc, const char* const argv[]);

} // namespace end

#endif /* XMESH_OPTIONS_H */
