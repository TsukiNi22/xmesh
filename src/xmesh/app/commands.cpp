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
##  @file commands.cpp

File Description:
##  One function per command
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/project/summary.hpp"
#include "xmesh/core/export/formats.hpp"
#include "xmesh/core/capture/import.hpp"
#include "xmesh/core/project/build.hpp"
#include "xmesh/core/recon/engines.hpp"
#include "xmesh/core/vision/vision.hpp"
#include "xmesh/core/export/splat.hpp"
#include "xmesh/core/mesh/measure.hpp"
#include "xmesh/platform/camera.hpp"
#include "xmesh/app/commands.hpp"
#include "x/app/paths/files.hpp"
#include "xmesh/ui/tty/tty.hpp"
#include "xmesh/ui/gui/gui.hpp"
#include "xmesh/ui/web/web.hpp"
#include "xmesh/app/parse.hpp"
#include "xmesh/app/link.hpp"
#include "xmesh/app/edit.hpp"
#include <algorithm>
#include <charconv>
#include <iostream>

// The target `index` of the command, else the usage of the command is the error
static const std::string& target(const xmesh::app::Options& options, const std::size_t index, const std::string& usage)
{
    if (options.targets.size() <= index)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "usage: xmesh " + usage);
    return options.targets[index];
}

static xmesh::project::Project opened(const xmesh::app::Options& options, const xmesh::project::Context& context, const std::string& usage)
{
    return xmesh::project::open_project(context.root(), target(options, 0, usage));
}

// The project of import and capture: created when it does not exist
static xmesh::project::Project opened_or_new(const xmesh::app::Options& options, const xmesh::project::Context& context,
    const xmesh::capture::Mode mode, const std::string& usage)
{
    const std::string& name = target(options, 0, usage);
    const std::vector<std::string> names = xmesh::project::list_projects(context.root());

    if (xmesh::project::valid_name(name) && std::find(names.begin(), names.end(), name) == names.end()
            && !std::filesystem::exists(std::filesystem::path(name) / "project.json"))
        return xmesh::project::create_project(context.root(), name, options.mode.empty() ? mode : xmesh::capture::mode_named(options.mode));
    return xmesh::project::open_project(context.root(), name);
}

static void advise_photos(const std::size_t photos)
{
    if (photos < 3) std::cout << "at least 3 photos are needed to build, 20 or more for a good result" << std::endl;
    else if (photos < 20) std::cout << photos << " photos: 20 or more give a better result" << std::endl;
}

static int command_new(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const std::string name = target(options, 0, "new <name> [--mode object|place|import|turntable]");
    const xmesh::capture::Mode mode = options.mode.empty() ? xmesh::capture::Mode::Import : xmesh::capture::mode_named(options.mode);

    std::cout << xmesh::project::create_project(context.root(), name, mode).folder().string() << std::endl;
    return OK;
}

static int command_import(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const std::string usage = "import <name> <photo|video|folder>... | <name> <file.xcap>";
    std::vector<std::filesystem::path> sources;
    xmesh::capture::VideoOptions video;

    // A capture file is a whole project of its own, never mixed with other photos
    if (std::filesystem::path(target(options, 1, usage)).extension() == ".xcap") {
        if (options.targets.size() != 2) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "usage: xmesh " + usage);

        const xmesh::project::Project imported = xmesh::project::import_project(context.root(), options.targets[0], options.targets[1]);
        const std::size_t taken = xmesh::capture::list_images(imported.capture()).size();

        std::cout << taken << " photos in " << imported.name() << std::endl;
        advise_photos(taken);
        return OK;
    }
    for (std::size_t i = 1; i < options.targets.size(); ++i)
        sources.emplace_back(options.targets[i]);
    video.ffmpeg = context.ffmpeg();

    const xmesh::project::Project project = opened_or_new(options, context, xmesh::capture::Mode::Import, usage);
    const xmesh::capture::ImportReport report = xmesh::capture::import_media(sources, project.capture(), video);
    const std::size_t photos = xmesh::capture::list_images(project.capture()).size();

    for (const std::string& skipped: report.skipped)
        std::cerr << "skipped " << skipped << std::endl;
    std::cout << report.added << " photos added, " << photos << " in " << project.name() << std::endl;
    advise_photos(photos);
    return OK;
}

static int command_capture(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const xmesh::project::Project project = opened_or_new(options, context, xmesh::capture::Mode::Object,
        "capture <name> [--device d] [--interval s] [--count n]");

    (void)xmesh::ui::run_capture(context, project, options.device, options.interval, options.count);
    advise_photos(xmesh::capture::list_images(project.capture()).size());
    return OK;
}

static int command_cameras(const xmesh::project::Context& context)
{
    const std::vector<xmesh::platform::Camera> cameras = xmesh::platform::list_cameras(context.ffmpeg());

    for (const xmesh::platform::Camera& camera: cameras)
        std::cout << camera.device << "  " << camera.name << std::endl;
    if (cameras.empty()) std::cout << "no camera found" << std::endl;
    return OK;
}

static int command_build(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    xmesh::project::Project project = opened(options, context, "build <name> [--engine e] [--quality q] [--no-gpu] [--marker mm]");
    xmesh::project::Settings settings = context.settings;

    if (!options.engine.empty()) settings.engine = options.engine;
    if (!options.quality.empty()) settings.quality = options.quality;
    if (options.noGpu) settings.gpu = false;
    // Refused now rather than after the camera poses
    (void)xmesh::recon::quality_named(settings.quality);
    (void)xmesh::recon::make_engine(settings.engine, {});
    if (options.marker) xmesh::project::declare_marker(project, *options.marker);
    if (!xmesh::ui::run_build(context, project, settings)) return KO;

    const xmesh::project::Project built(project.folder()); // the job wrote it

    std::cout << xmesh::project::summary_text(xmesh::project::summarize(built, true));
    return OK;
}

static int command_splat(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const xmesh::project::Project project = opened(options, context, "splat <name>");

    if (!xmesh::ui::run_splats(context, project, context.settings)) return KO;
    std::cout << project.splatFile().string() << std::endl;
    return OK;
}

static int command_scale(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const std::string usage = "scale <name> --distance s | --reference card|a4 --corners p | --marker mm";
    xmesh::project::Project project = opened(options, context, usage);

    if (options.marker) {
        if (!xmesh::ui::run_marker(project, *options.marker)) return KO;
        std::cout << xmesh::project::summary_text(xmesh::project::summarize(xmesh::project::Project(project.folder()), true));
        return OK;
    } else if (!options.distance.empty()) {
        (void)project.rescale(xmesh::app::parse_segments(options.distance), xmesh::scale::Source::Distance);
    } else if (!options.reference.empty() && !options.corners.empty()) {
        const std::vector<xmesh::geometry::Vec3> corners = xmesh::app::parse_points(options.corners);

        (void)project.rescale(xmesh::scale::reference_segments(corners, xmesh::scale::reference_named(options.reference)),
            xmesh::scale::Source::Reference);
    } else {
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "usage: xmesh " + usage);
    }
    std::cout << xmesh::project::summary_text(xmesh::project::summarize(project, true));
    return OK;
}

static int command_export(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const std::string usage = "export <name> <file.glb|.obj|.ply|.stl|.splat|.xcap> [--unit m|cm|mm] [--splats] [--force]";
    const std::filesystem::path file = target(options, 1, usage);
    const xmesh::project::Project project = opened(options, context, usage);

    // The capture itself, to carry it to another machine
    if (file.extension() == ".xcap") {
        xmesh::capture::pack_capture(project.capture(), file, options.force);
        std::cout << file.string() << std::endl;
        return OK;
    }

    // The gaussian splats, always in metres: a .splat is nothing else, a .ply must be asked for
    if (options.splats || file.extension() == ".splat") {
        xmesh::io::save_splats(project.loadSplats(), file, options.force);
        std::cout << file.string() << std::endl;
        return OK;
    }

    const std::string asked = options.unit.empty() ? context.settings.unit : options.unit;
    std::optional<xmesh::io::Unit> unit;

    if (!asked.empty()) unit = xmesh::io::unit_named(asked);

    const xmesh::mesh::Mesh mesh = project.loadModel();

    if (!mesh.scaled) std::cerr << "warning: the model is unscaled, its sizes mean nothing (see xmesh scale)" << std::endl;
    for (const std::filesystem::path& written: xmesh::io::save_mesh(mesh, file, unit, options.force))
        std::cout << written.string() << std::endl;
    return OK;
}

static int command_list(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const std::vector<std::string> names = xmesh::project::list_projects(context.root());
    x::app::Value all = x::app::Value::array();

    if (names.empty() && !options.common.json)
        std::cerr << "no project yet: xmesh new <name>, or xmesh import <name> <photos>" << std::endl;
    for (const std::string& name: names) {
        const xmesh::project::Summary summary = xmesh::project::summarize(xmesh::project::open_project(context.root(), name), false);

        if (options.common.json) all.push_back(xmesh::project::summary_json(summary));
        else std::cout << summary.name << "  " << summary.mode << "  " << summary.photos << " photos  "
            << (summary.built ? "built" : "not built") << "  " << xmesh::scale::source_name(summary.estimate.source) << std::endl;
    }
    if (options.common.json) std::cout << all.dump(2) << std::endl;
    return OK;
}

static int command_show(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const xmesh::project::Summary summary = xmesh::project::summarize(opened(options, context, "show <name> [--json]"), true);

    if (options.common.json) std::cout << xmesh::project::summary_json(summary).dump(2) << std::endl;
    else std::cout << xmesh::project::summary_text(summary);
    return OK;
}

static int command_measure(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const std::string usage = "measure <name> [--points 'x,y,z;...' [--height x,y,z]] [--json]";
    const xmesh::project::Project project = opened(options, context, usage);
    const bool scaled = project.estimate().source != xmesh::scale::Source::None;
    std::vector<xmesh::mesh::Line> lines;
    x::app::Value value;
    bool open = false;

    if (options.points.empty() && !options.height.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "usage: xmesh " + usage);
    if (options.points.empty()) {
        const xmesh::mesh::Figures figures = xmesh::mesh::figures(project.loadModel());

        lines = xmesh::mesh::figure_lines(figures, scaled);
        value = xmesh::mesh::figures_json(figures, scaled);
        open = !figures.volume;
    } else {
        std::optional<xmesh::geometry::Vec3> height;

        if (!options.height.empty()) height = xmesh::app::parse_point(options.height);

        const xmesh::mesh::Measure measure = xmesh::mesh::measure(xmesh::app::parse_points(options.points), height);

        lines = xmesh::mesh::measure_lines(measure, scaled);
        value = xmesh::mesh::measure_json(measure, scaled);
    }

    if (!scaled) std::cerr << "warning: the model is unscaled, its sizes mean nothing (see xmesh scale)" << std::endl;
    if (options.common.json) {
        std::cout << value.dump(2) << std::endl;
        return OK;
    }
    for (const auto &[name, text]: lines)
        std::cout << name << ": " << text << std::endl;
    if (open) std::cout << "volume: none, the model is open (xmesh clean --solid closes it)" << std::endl;
    return OK;
}

static int command_delete(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const std::string name = target(options, 0, "delete <name> [--yes]");
    std::string answer;

    if (!options.yes) {
        std::cout << "Delete the project " << name << " with its photos and model? [y/N] " << std::flush;
        if (!std::getline(std::cin, answer) || (answer != "y" && answer != "Y")) {
            std::cout << "nothing deleted" << std::endl;
            return KO;
        }
    }
    xmesh::project::remove_project(context.root(), name);
    std::cout << name << " deleted" << std::endl;
    return OK;
}

static int command_marker(const xmesh::app::Options& options)
{
    const std::string usage = "marker <id 0-49> <side in mm> <file.svg> [--force]";
    const std::filesystem::path file = target(options, 2, usage);
    const std::string& number = options.targets[0];
    const double size = xmesh::app::parse_length(options.targets[1]) * 1000.0;
    int id = -1;
    const std::from_chars_result read = std::from_chars(number.data(), number.data() + number.size(), id);

    if (read.ec != std::errc() || read.ptr != number.data() + number.size() || id < 0 || id > 49)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "marker id from 0 to 49, not " + number);
    if (std::filesystem::exists(file) && !options.force)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "the file exists (--force replaces it): " + file.string());
    x::app::write_file(file, xmesh::vision::marker_svg(id, size), x::app::Access::Shared);
    std::cout << file.string() << ": print at 100%, then check the side or the 150 mm bar with a ruler" << std::endl;
    return OK;
}

static int open_interface(const xmesh::app::Options& options, xmesh::project::Context& context)
{
    const std::string project = options.targets.empty() ? "" : options.targets.front();

    switch (options.common.interface) {
        case x::app::Interface::Tty: return xmesh::ui::run_tty(context);
        case x::app::Interface::Gui: return xmesh::ui::run_gui(context, project);
        case x::app::Interface::Web: return xmesh::ui::run_web(context, project, options.port);
        default: break;
    }
    if (xmesh::ui::gui_available()) return xmesh::ui::run_gui(context, project);
    // `view` shows a model: the terminal cannot
    if (options.command == "view") return xmesh::ui::run_web(context, project, options.port);
    return xmesh::ui::run_tty(context);
}

_nodiscard int xmesh::app::execute(const xmesh::app::Options& options, xmesh::project::Context& context)
{
    const std::string& command = options.command;

    if (command == "new") return command_new(options, context);
    if (command == "import") return command_import(options, context);
    if (command == "capture") return command_capture(options, context);
    if (command == "cameras") return command_cameras(context);
    if (command == "build") return command_build(options, context);
    if (command == "splat") return command_splat(options, context);
    if (command == "scale") return command_scale(options, context);
    if (command == "export") return command_export(options, context);
    if (command == "list") return command_list(options, context);
    if (command == "show") return command_show(options, context);
    if (command == "delete") return command_delete(options, context);
    if (command == "measure") return command_measure(options, context);
    if (command == "marker") return command_marker(options);
    if (command == "serve") return xmesh::app::command_serve(options, context);
    if (command == "send") return xmesh::app::command_send(options, context);
    if (command == "jobs") return xmesh::app::command_jobs(options, context);
    if (command == "devices") return xmesh::app::command_devices(options, context);
    if (command == "masks") return xmesh::app::command_masks(options, context);
    if (command == "clean") return xmesh::app::command_clean(options, context);
    if (command == "merge") return xmesh::app::command_merge(options, context);
    if (command == "plan") return xmesh::app::command_plan(options, context);
    if (command == "compare") return xmesh::app::command_compare(options, context);
    return open_interface(options, context);
}
