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
##  @file main.cpp

File Description:
##  Entry point of xmesh
\**************************************************************/

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h> // SetConsoleOutputCP (before libutils: its _unused macro clashes)
#endif
#define _Attribute
#define _Exception
#define _Arguments
#include <utils/utils.hpp>
#include "x/app/cli/completion.hpp"
#include "xmesh/app/commands.hpp"
#include "xmesh/app/options.hpp"
#include <iostream>

static constexpr const char* DESCRIPTION =
    "Photos or a phone walk-through turned into a 3D file at real scale, on your own machines.\n"
    "Commands:\n"
    "  xmesh                                 the interface (graphical, or in the terminal with --tty / without display)\n"
    "  xmesh new <name> [--mode m]           create a project\n"
    "  xmesh import <name> <file|folder>...  add photos or videos, or one capture file .xcap (the project is created)\n"
    "  xmesh capture <name>                  take photos with a camera of this computer\n"
    "  xmesh cameras                         list the cameras\n"
    "  xmesh build <name>                    rebuild the model (Ctrl+C stops, a next build resumes)\n"
    "  xmesh scale <name> ...                --distance, --reference with --corners, or --marker\n"
    "  xmesh splat <name>                    train the gaussian splats of a built model (Brush)\n"
    "  xmesh export <name> <file>            write .glb, .obj, .ply, .stl, .splat, or the capture as .xcap\n"
    "  xmesh measure <name> [--points p]     area and volume of the model, or of picked points\n"
    "  xmesh list | show <name> | delete <name>\n"
    "  xmesh marker <id> <mm> <file.svg>     printable marker giving the scale\n"
    "  xmesh masks <name> [--background photo]   cut the object out of its photos (turntable)\n"
    "  xmesh clean <name> [steps] | --reset      crop, floor, holes, pieces, solid, fewer triangles\n"
    "  xmesh merge <name> <other>                add what a second pass saw\n"
    "  xmesh plan <name> <file.svg|.pdf>         2D floor plan of a room, at a usual printing scale\n"
    "  xmesh compare <name> <other>              what differs between two scans, figures and coloured copies\n"
    "  xmesh view [name]                     the 3D viewer (--web: in the browser)\n"
    "  xmesh serve                           compute for a phone or another machine, paired with the code shown\n"
    "                                        (a new one also needs a yes here, --no-confirm: the code alone)\n"
    "  xmesh send <name|file.xcap> <node>    rebuild on that node, then fetch the model and its log\n"
    "  xmesh jobs <node> [cancel|remove|get <id>]           the jobs of this machine on a node\n"
    "  xmesh devices [revoke|trust|untrust <id>|forget <node>]  paired devices, known nodes";

// Returns the exit code of the run
static int run(const int argc, const char* const argv[])
{
    utils::arguments::ArgParser parser("xmesh", DESCRIPTION);

    xmesh::app::declare_options(parser);

    const xmesh::app::Options options = xmesh::app::read_options(parser, argc, argv);

    if (options.common.version) {
        std::cout << "xmesh " XMESH_VERSION << std::endl;
        return OK;
    }
    if (!options.common.completion.empty()) {
        const std::optional<x::app::Shell> shell = x::app::shell_named(options.common.completion);
        const x::app::Completion completion = {"xmesh", xmesh::app::command_names(), {
            {"mode", {"object", "place", "import", "turntable"}},
            {"engine", {"openmvs", "colmap-dense", "alicevision"}},
            {"quality", {"preview", "normal", "high"}},
            {"unit", {"m", "cm", "mm"}},
            {"reference", {"card", "a4"}},
        }};

        if (!shell)
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "completion: bash, zsh or fish");
        std::cout << x::app::completion_script(*shell, parser, completion);
        return OK;
    }

    xmesh::project::Context context = xmesh::project::load_context();

    if (options.common.doctor) {
        const std::vector<x::app::Finding> findings = xmesh::app::diagnose(context);

        if (options.common.json) std::cout << x::app::report_json(findings).dump(2) << std::endl;
        else std::cout << x::app::report_text(findings);
        return x::app::healthy(findings) ? OK : KO;
    }
    return xmesh::app::execute(options, context);
}

_cold int main(int argc, char* argv[])
{
    #ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8); // the texts hold non-ASCII characters
    #endif

    try {
        return run(argc, argv);
    } catch (const utils::exception::IException& e) {
        if (e.isNone() && e.getCode() == utils::exception::InternalCode::Exit) return OK;
        std::cerr << e.formated() << std::endl;
        return KO;
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return KO;
    }
}
