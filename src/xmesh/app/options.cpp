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
##  @file options.cpp

File Description:
##  Split the command and its targets from the flags, then read them
\**************************************************************/

#define _Attribute
#define _Exception
#define _Arguments
#include <utils/utils.hpp>
#include "xmesh/app/options.hpp"
#include <algorithm>

_nodiscard const std::vector<std::string>& xmesh::app::command_names(void)
{
    static const std::vector<std::string> names = {
        "new", "import", "capture", "cameras", "build", "scale", "export", "list", "show", "delete", "marker", "view",
        "serve", "send", "jobs", "devices", "masks", "clean", "merge", "measure", "splat",
        "plan", "compare",
    };

    return names;
}

_nodiscard static std::optional<std::string> positive_hook(const std::string& option)
{
    if (utils::arguments::defaultDoubleParsingHook(option).has_value() || !(std::stod(option) > 0))
        return "a number above 0 is expected, not " + option;
    return std::nullopt;
}

void xmesh::app::declare_options(utils::arguments::ArgParser& parser)
{
    const std::vector<std::tuple<std::string, std::string, std::string>> values = {
        {"mode", "name", "new: object, place, import or turntable (default: import)"},
        {"engine", "name", "build: openmvs, colmap-dense or alicevision"},
        {"quality", "level", "build: preview, normal or high"},
        {"unit", "unit", "export: m, cm or mm (default: of the format)"},
        {"distance", "segments", "scale: 'x,y,z:x,y,z:length[mm|cm|m]', several separated by ';'"},
        {"reference", "object", "scale: card or a4, with --corners"},
        {"corners", "points", "scale: the 4 corners of the reference (where two edges would meet), 'x,y,z;...' in order around it"},
        {"device", "device", "capture: camera to use (default: the first one)"},
        {"code", "code", "send, jobs: pairing code shown by the node"},
        {"address", "ip", "serve: address listened on (default: every interface)"},
        {"background", "photo", "masks: photo of the scene without the object, taken from the same place"},
        {"crop", "box", "clean: keep what is inside 'x,y,z:x,y,z' (two opposite corners)"},
        {"points", "points", "merge, compare: 3 or more places of the second pass, when the fit fails; measure: the points, 'x,y,z;...'"},
        {"onto", "points", "merge, compare: the same places on the model of the project, in the same order"},
        {"height", "point", "measure: a point 'x,y,z' above the outline, for a height and a volume"},
        {"cut", "length", "plan: height of the cut above the floor, '1.2m' (default: 1.2 m)"},
        {"tolerance", "length", "compare: distance under which nothing changed, '10mm' (default: 0.5 % of the size)"},
    };

    parser.setDefaultUsage();
    for (const auto &[name, value, description]: values)
        parser.setFlag(name, {"", "", name, ""}, {{value, true, utils::arguments::defaultTrueParsingHook}}, description);
    parser.setFlag("marker", {"", "", "marker", ""}, {{"mm", true, positive_hook}}, "scale, build: side of the printed markers of the scene, wins over phone positions");
    parser.setFlag("interval", {"", "", "interval", ""}, {{"seconds", true, positive_hook}}, "capture: time between two photos (default: 1)");
    parser.setFlag("count", {"", "", "count", ""}, {{"photos", true, utils::arguments::defaultSizetParsingHook}}, "capture: photos to take (default: 40)");
    parser.setFlag("port", {"p", "", "port", "XMESH_PORT"}, {{"port", true, utils::arguments::defaultInt32ParsingHook}}, "view: port of the web viewer (default: a free one), serve: port of the node");
    parser.setFlag("faces", {"", "", "faces", ""}, {{"triangles", true, utils::arguments::defaultSizetParsingHook}}, "clean: most triangles kept");
    parser.setFlag("floor", {"", "", "floor", ""}, {}, "clean: remove the floor or table under the object");
    parser.setFlag("pieces", {"", "", "pieces", ""}, {}, "clean: remove the small loose pieces");
    parser.setFlag("holes", {"", "", "holes", ""}, {}, "clean: close the holes");
    parser.setFlag("smooth", {"", "", "smooth", ""}, {}, "clean: smooth the surface");
    parser.setFlag("splats", {"", "", "splats", ""}, {}, "export: the gaussian splats instead of the mesh, a .splat always is");
    parser.setFlag("solid", {"", "", "solid", ""}, {}, "clean: closed solid for printing, the texture is lost");
    parser.setFlag("reset", {"", "", "reset", ""}, {}, "clean: back to the model of the build");
    parser.setFlag("no-gpu", {"", "", "no-gpu", ""}, {}, "build: run on the processor only");
    parser.setFlag("force", {"f", "", "force", ""}, {}, "export, send, jobs: replace the files that exist, masks: compute them again");
    parser.setFlag("yes", {"y", "", "yes", ""}, {}, "delete: do not ask");
    parser.setFlag("confirm", {"", "", "confirm", ""}, {}, "serve: a device that is not trusted also needs a yes here (the default)");
    parser.setFlag("no-confirm", {"", "", "no-confirm", ""}, {}, "serve: the pairing code alone is enough");
    x::app::add_common_flags(parser, x::app::CommonFlag::Tty | x::app::CommonFlag::Gui | x::app::CommonFlag::Web | x::app::CommonFlag::Json
        | x::app::CommonFlag::Doctor | x::app::CommonFlag::Completion | x::app::CommonFlag::Version);
}

// "-x" or "--x" of every flag that takes a value: the word after it is never a command or a target
static std::vector<std::string> value_flags(const utils::arguments::ArgParser& parser)
{
    std::vector<std::string> names;

    for (const auto &[_, flag]: parser.getFlags()) {
        const auto &[shortName, fullName, longName, environment] = flag.flag;

        if (flag.options.empty()) continue;
        if (!shortName.empty()) names.push_back("-" + shortName);
        if (!fullName.empty()) names.push_back("-" + fullName);
        if (!longName.empty()) names.push_back("--" + longName);
    }
    return names;
}

_nodiscard xmesh::app::Options xmesh::app::read_options(const utils::arguments::ArgParser& parser, const int argc, const char* const argv[])
{
    const std::vector<std::string> valued = value_flags(parser);
    std::vector<std::string> flags = {argc > 0 ? argv[0] : "xmesh"};
    xmesh::app::Options options;

    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        const bool value = std::find(valued.begin(), valued.end(), flags.back()) != valued.end();

        if (value || argument.starts_with('-')) {
            flags.push_back(argument);
        } else if (options.command.empty()) {
            const std::vector<std::string>& names = xmesh::app::command_names();

            if (std::find(names.begin(), names.end(), argument) == names.end())
                throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "unknown command " + argument + ", see xmesh --help");
            options.command = argument;
        } else {
            options.targets.push_back(argument);
        }
    }

    const utils::arguments::ParsedUsages usages = parser.parse(flags);

    options.common = x::app::read_common(usages);
    for (const auto &[id, _, values]: usages.front().arguments) {
        const std::string value = values.empty() ? "" : values.front();

        if (id == "mode") options.mode = value;
        else if (id == "engine") options.engine = value;
        else if (id == "quality") options.quality = value;
        else if (id == "unit") options.unit = value;
        else if (id == "distance") options.distance = value;
        else if (id == "reference") options.reference = value;
        else if (id == "corners") options.corners = value;
        else if (id == "device") options.device = value;
        else if (id == "code") options.code = value;
        else if (id == "address") options.address = value;
        else if (id == "background") options.background = value;
        else if (id == "crop") options.crop = value;
        else if (id == "points") options.points = value;
        else if (id == "onto") options.onto = value;
        else if (id == "height") options.height = value;
        else if (id == "cut") options.cut = value;
        else if (id == "tolerance") options.tolerance = value;
        else if (id == "faces") options.faces = std::stoull(value);
        else if (id == "floor") options.floor = true;
        else if (id == "pieces") options.pieces = true;
        else if (id == "holes") options.holes = true;
        else if (id == "smooth") options.smooth = true;
        else if (id == "solid") options.solid = true;
        else if (id == "splats") options.splats = true;
        else if (id == "reset") options.reset = true;
        else if (id == "marker") options.marker = std::stod(value);
        else if (id == "interval") options.interval = std::stod(value);
        else if (id == "count") options.count = std::stoull(value);
        else if (id == "port") options.port = std::stoi(value);
        else if (id == "no-gpu") options.noGpu = true;
        else if (id == "force") options.force = true;
        else if (id == "yes") options.yes = true;
        else if (id == "confirm") options.confirm = true;
        else if (id == "no-confirm") options.confirm = false;
    }
    if (options.port < 0 || options.port > 65535)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "port: " + std::to_string(options.port));
    return options;
}
