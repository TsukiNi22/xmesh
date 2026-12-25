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
##  @file build.cpp

File Description:
##  From the photos of a project to its model
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/capture/Capture.hpp"
#include "xmesh/core/export/formats.hpp"
#include "xmesh/core/capture/masks.hpp"
#include "xmesh/core/project/build.hpp"
#include "xmesh/core/recon/engines.hpp"
#include "xmesh/core/vision/vision.hpp"
#include "xmesh/core/recon/sparse.hpp"
#include "x/app/settings/Document.hpp"
#include "xmesh/core/capture/zip.hpp"
#include "xmesh/core/scale/scale.hpp"
#include "xmesh/platform/machine.hpp"
#include "x/app/paths/files.hpp"
#include "x/app/log/TextLog.hpp"
#include <algorithm>
#include <stdexcept>
#include <format>

_nodiscard xmesh::recon::Toolbox xmesh::project::toolbox(const xmesh::project::Settings& settings)
{
    std::map<std::string, std::string> programs = {
        {"colmap", settings.colmap},
        {"meshroom_batch", settings.meshroom},
        {"brush", settings.brush},
        {"ffmpeg", settings.ffmpeg},
    };

    if (!settings.openmvs.empty()) {
        for (const char* name: {"InterfaceCOLMAP", "DensifyPointCloud", "ReconstructMesh", "RefineMesh", "TextureMesh"})
            programs[name] = (std::filesystem::path(settings.openmvs) / name).string();
    }
    return xmesh::recon::make_toolbox(programs, settings.splatArguments);
}

// Frames cut from a video follow each other: they are matched with their neighbours only
static bool sequential(const std::vector<std::string>& images)
{
    return !images.empty() && std::all_of(images.begin(), images.end(), [](const std::string& name) {
        return name.size() > 10 && name.ends_with(".jpg") && name[name.size() - 10] == '_'
            && name.find_first_not_of("0123456789", name.size() - 9) == name.size() - 4;
    });
}

// Throws InvalidArgument: no side. Throws InvalidAction: built without OpenCV
static void check_marker(const double millimetres)
{
    if (!(millimetres > 0))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "marker side in millimetres, above 0");
    if (!xmesh::vision::available())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "xmesh is built without OpenCV: markers are not read");
}

// COLMAP left the cameras of the model: an engine with its own cameras has its own frame
static bool has_cameras(xmesh::project::Project& project)
{
    return project.document().get("build.engine", "") != "alicevision"
        && std::filesystem::exists(project.workspace().text() / "images.txt");
}

// Side of the marker announced by the capture, in millimetres. 0: none, or built without OpenCV
static double declared_side(const std::filesystem::path& capture)
{
    x::app::Document declared(capture / "scale.json");

    if (!xmesh::vision::available() || !declared.load()) return 0;

    const double millimetres = declared.get("marker_mm", 0.0);

    return millimetres > 0 ? millimetres : 0;
}

static void write_side(const xmesh::project::Project& project, const double millimetres)
{
    x::app::Document declared(project.captureFolder() / "scale.json");

    (void)declared.load();
    declared.set("marker_mm", millimetres);
    declared.save();
}

// Scale measured on the markers, the project is not changed. None: not found in the photos, or stopped.
// `why`: what was seen of a marker not used
static std::optional<xmesh::scale::Estimate> read_marker(const xmesh::project::Project& project,
    const std::vector<xmesh::recon::View>& views, const double millimetres, const xmesh::scale::Progress& progress,
    const std::stop_token& stop, std::vector<std::string>& why)
{
    // The markers are seen on the undistorted images, in the units of the model
    const xmesh::scale::MarkerSides sides = xmesh::scale::marker_segments(views, project.workspace().dense() / "images",
        millimetres / 1000.0, progress, stop);
    std::optional<xmesh::scale::Estimate> estimate = xmesh::scale::from_segments(sides.segments, xmesh::scale::Source::Marker);

    if (stop.stop_requested()) return std::nullopt;
    if (estimate) estimate->warnings = sides.warnings;
    else why = sides.warnings;
    return estimate;
}

static std::string not_found(const std::vector<std::string>& why)
{
    std::string text = "marker not found in the photos";

    for (std::size_t i = 0; i < why.size(); ++i)
        text += (i == 0 ? ": " : "; ") + why[i];
    return text;
}

bool xmesh::project::build_model(xmesh::project::Project& project, const xmesh::project::Settings& settings,
    x::app::JobControl& control, const xmesh::recon::Output& log, const xmesh::recon::Runner& runner)
{
    const xmesh::capture::Capture capture = project.capture();
    const std::vector<std::string> images = xmesh::capture::list_images(capture);
    xmesh::recon::Workspace space = project.workspace();
    const xmesh::recon::Toolbox tools = xmesh::project::toolbox(settings);
    const std::unique_ptr<xmesh::recon::IEngine> surface = xmesh::recon::make_engine(settings.engine, tools);
    xmesh::recon::Options options;
    std::vector<xmesh::recon::Step> steps;

    if (images.size() < 3)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Empty, "at least 3 photos are needed, 20 or more for a good result");
    options.quality = xmesh::recon::quality_named(settings.quality);
    options.maxImageSize = settings.maxImageSize;
    // Without an NVIDIA card the engines must be told: they stop instead of falling back
    options.gpu = false;
    if (settings.gpu) {
        xmesh::platform::Machine machine;

        xmesh::platform::read_gpu(machine);
        options.gpu = !machine.gpu.empty();
    }
    options.sequential = sequential(images);
    // A turntable is rebuilt from the object alone: what does not turn would fix the cameras in place
    if (capture.mode == xmesh::capture::Mode::Turntable && !xmesh::capture::all_masked(capture)) {
        const xmesh::capture::MaskProgress masked = [&control](const std::size_t done, const std::size_t total) {
            control.progress(done, total, "masks");
        };

        (void)xmesh::capture::make_masks(capture, false, masked, control.token());
        if (control.cancelled()) return false;
    }
    options.masks = xmesh::capture::all_masked(capture);
    if (options.masks && xmesh::vision::available()) space.painted = space.work / "painted";
    options.splatSteps = settings.splatSteps;

    if (surface->role() != xmesh::recon::Role::Full)
        steps = xmesh::recon::make_colmap_poses(tools)->plan(space, options);
    for (xmesh::recon::Step& step: surface->plan(space, options))
        steps.push_back(std::move(step));

    // Another set of photos starts from an empty work folder: the engines would mix both
    std::string inputs = options.masks ? "masks" : "";
    for (const std::string& image: images) {
        inputs += "/" + image + ":" + std::to_string(std::filesystem::file_size(capture.images() / image));
        if (options.masks) inputs += ":" + std::to_string(std::filesystem::file_size(capture.masks() / (image + ".png")));
    }
    if (project.document().get("build.inputs", "") != inputs) {
        (void)std::filesystem::remove_all(space.work);
        project.document().set("build.inputs", inputs);
        project.document().save();
    }
    (void)std::filesystem::create_directories(space.work);
    if (!space.painted.empty()) {
        xmesh::capture::paint_images(capture, space.painted, control.token());
        if (control.cancelled()) return false;
    }

    if (!xmesh::recon::run_steps(steps, inputs, control, log, runner)) return false;

    control.progress(steps.size(), steps.size(), "model");
    project.saveModel(xmesh::io::load_mesh(surface->result(space)));
    project.document().set("build.engine", settings.engine);
    project.document().set("build.quality", settings.quality);

    // The same cameras give the same frame: a measure taken on the previous model still holds
    const std::optional<std::string> cameras = x::app::read_file(space.text() / "images.txt");
    const std::uint32_t frame = cameras ? xmesh::capture::crc32(*cameras) : 0;
    const bool kept = frame != 0 && project.document().get("build.frame", std::uint32_t{0}) == frame;

    project.document().set("build.frame", frame);
    project.document().save();
    if (!kept) {
        (void)std::filesystem::remove(project.splatFile()); // splats of other cameras would not fit

        const xmesh::scale::Progress read = [&control](const std::size_t done, const std::size_t total) {
            control.progress(done, total, "markers");
        };

        // Stopped while the markers were read: the next build places the model again
        if (!xmesh::project::orient(project, read, control.token())) {
            project.document().set("build.frame", std::uint32_t{0});
            project.document().save();
            return false;
        }

        for (const std::string& warning: project.estimate().warnings)
            log("warning: " + warning + "\n");
    } else if (const double side = declared_side(capture.folder);
        side > 0 && has_cameras(project) && side != project.document().get("scale.marker", 0.0)) {
        // A marker announced since the model was placed (build --marker): the scale is kept when it is not found
        const xmesh::scale::Progress read = [&control](const std::size_t done, const std::size_t total) {
            control.progress(done, total, "markers");
        };
        std::vector<std::string> why;
        std::optional<xmesh::scale::Estimate> marker = read_marker(project, xmesh::recon::read_views(space.text()), side,
            read, control.token(), why);

        if (control.token().stop_requested()) return false;
        if (!marker) {
            marker = project.estimate(); // the scale stays, what was not read is told
            marker->warnings.push_back(not_found(why));
        }
        project.setFactor(marker->factor, *marker);
        for (const std::string& warning: marker->warnings)
            log("warning: " + warning + "\n");
        project.document().set("scale.marker", side);
        project.document().save();
    }
    return true;
}

bool xmesh::project::build_splats(xmesh::project::Project& project, const xmesh::project::Settings& settings,
    x::app::JobControl& control, const xmesh::recon::Output& log, const xmesh::recon::Runner& runner)
{
    const xmesh::recon::Workspace space = project.workspace();
    const std::unique_ptr<xmesh::recon::IEngine> splats = xmesh::recon::make_engine("brush", xmesh::project::toolbox(settings));
    xmesh::recon::Options options;

    // AliceVision has its own cameras: what COLMAP left of an earlier build is in another frame
    if (!project.hasModel() || project.document().get("build.engine", "") == "alicevision" || !std::filesystem::is_directory(space.dense() / "images") || !std::filesystem::exists(space.text() / "images.txt"))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
            "splats start from the cameras of the model: build it first, with the openmvs or colmap-dense engine");
    options.splatSteps = settings.splatSteps;

    const std::string inputs = "splats:" + std::to_string(project.document().get("build.frame", std::uint32_t{0}))
        + ":" + project.document().get("build.inputs", "");

    if (!xmesh::recon::run_steps(splats->plan(space, options), inputs, control, log, runner)) return false;

    // Read before the copy: a file that is not splats never replaces the previous ones
    (void)xmesh::io::load_splats(splats->result(space));

    const std::filesystem::path partial = project.splatFile().string() + ".part";

    (void)std::filesystem::copy_file(splats->result(space), partial, std::filesystem::copy_options::overwrite_existing);
    std::filesystem::rename(partial, project.splatFile());
    return true;
}

bool xmesh::project::orient(xmesh::project::Project& project, const xmesh::scale::Progress& progress, const std::stop_token& stop)
{
    // An engine with its own cameras: its model is shown as it is
    if (!has_cameras(project)) {
        project.setTransform({}, {});
        return true;
    }

    const xmesh::capture::Capture capture = project.capture();
    const std::vector<xmesh::recon::View> views = xmesh::recon::read_views(project.workspace().text());
    const std::optional<std::pair<xmesh::geometry::Similarity, xmesh::scale::Estimate>> poses = xmesh::scale::from_poses(views, xmesh::capture::read_poses(capture));

    // The printed side of an announced marker wins, the positions of the phone are the fallback.
    // Read before the transform is touched
    const double side = declared_side(capture.folder);
    std::optional<xmesh::scale::Estimate> marker;
    std::vector<std::string> why;

    if (side > 0) marker = read_marker(project, views, side, progress, stop, why);

    xmesh::scale::Estimate fallback = poses ? poses->second : xmesh::scale::Estimate{};

    if (side > 0 && !marker) fallback.warnings.push_back(not_found(why));
    project.setTransform(poses ? poses->first : xmesh::scale::upright(views), fallback);
    if (marker) project.setFactor(marker->factor, *marker);
    project.document().set("scale.marker", side);
    project.document().save();
    return !stop.stop_requested();
}

void xmesh::project::declare_marker(xmesh::project::Project& project, const double millimetres)
{
    check_marker(millimetres);
    write_side(project, millimetres);
    project.document().set("scale.marker", 0.0); // to be read, even on a model already placed
    project.document().save();
}

bool xmesh::project::set_marker(xmesh::project::Project& project, const double millimetres, const xmesh::scale::Progress& progress,
    const std::stop_token& stop)
{
    check_marker(millimetres);
    if (!project.hasModel()) {
        xmesh::project::declare_marker(project, millimetres);
        return true;
    }
    if (!has_cameras(project))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
            "markers are not read on a model of this engine: scale it by a distance or an object");

    // Kept with the capture: the next build reads it too
    write_side(project, millimetres);
    project.document().set("scale.marker", millimetres);
    project.document().save();

    std::vector<std::string> why;
    const std::optional<xmesh::scale::Estimate> marker = read_marker(project,
        xmesh::recon::read_views(project.workspace().text()), millimetres, progress, stop, why);

    if (stop.stop_requested()) return false;
    if (!marker) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, not_found(why));
    project.setFactor(marker->factor, *marker);
    return true;
}

_nodiscard std::unique_ptr<x::app::Job> xmesh::project::make_marker_job(const std::filesystem::path& folder, const double millimetres,
    x::app::JobListener listener)
{
    // Refused now rather than in the job
    check_marker(millimetres);

    const std::shared_ptr<xmesh::project::Project> project = std::make_shared<xmesh::project::Project>(folder);
    const x::app::JobWork work = [project, millimetres](x::app::JobControl& control) {
        const xmesh::scale::Progress read = [&control](const std::size_t done, const std::size_t total) {
            control.progress(done, total, std::format("markers, photo {}/{}", done + 1, total));
        };

        // A job shows what(), the message is in info()
        try {
            (void)xmesh::project::set_marker(*project, millimetres, read, control.token());
        } catch (const utils::exception::IException& e) {
            throw std::runtime_error(e.info()); // xstyle: ignore LU-EXCEPTION (x::app::Job reports what())
        }
    };

    return std::make_unique<x::app::Job>("marker " + project->name(), work, std::filesystem::path{}, std::move(listener));
}

_nodiscard std::unique_ptr<x::app::Job> xmesh::project::make_splat_job(const std::filesystem::path& folder,
    const xmesh::project::Settings& settings, x::app::JobListener listener, xmesh::recon::Output extra)
{
    const std::shared_ptr<xmesh::project::Project> project = std::make_shared<xmesh::project::Project>(folder);
    const std::shared_ptr<x::app::TextLog> log = std::make_shared<x::app::TextLog>(project->logFile());
    const x::app::JobWork work = [project, log, settings, extra](x::app::JobControl& control) {
        const xmesh::recon::Output output = [&log, &extra](std::string_view text) {
            log->write(text);
            if (extra) extra(text);
        };

        (void)xmesh::project::build_splats(*project, settings, control, output);
    };

    return std::make_unique<x::app::Job>("splats " + project->name(), work, project->splatCheckpoint(), std::move(listener));
}

_nodiscard std::unique_ptr<x::app::Job> xmesh::project::make_build_job(const std::filesystem::path& folder,
    const xmesh::project::Settings& settings, x::app::JobListener listener, xmesh::recon::Output extra)
{
    const std::shared_ptr<xmesh::project::Project> project = std::make_shared<xmesh::project::Project>(folder);
    const std::shared_ptr<x::app::TextLog> log = std::make_shared<x::app::TextLog>(project->logFile());
    const x::app::JobWork work = [project, log, settings, extra](x::app::JobControl& control) {
        const xmesh::recon::Output output = [&log, &extra](std::string_view text) {
            log->write(text);
            if (extra) extra(text);
        };

        (void)xmesh::project::build_model(*project, settings, control, output);
    };

    return std::make_unique<x::app::Job>("build " + project->name(), work, project->checkpointFile(), std::move(listener));
}
