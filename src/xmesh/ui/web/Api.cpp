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
##  @file Api.cpp

File Description:
##  Requests of the web viewer
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/project/summary.hpp"
#include "xmesh/core/project/compare.hpp"
#include "xmesh/core/mesh/floorplan.hpp"
#include "xmesh/core/export/formats.hpp"
#include "xmesh/core/project/build.hpp"
#include "xmesh/core/vision/vision.hpp"
#include "xmesh/core/export/splat.hpp"
#include "xmesh/core/project/edit.hpp"
#include "xmesh/core/mesh/measure.hpp"
#include "xmesh/core/export/plan.hpp"
#include "xmesh/core/capture/zip.hpp"
#include "xmesh/core/scale/scale.hpp"
#include "x/app/paths/files.hpp"
#include "xmesh/ui/web/Api.hpp"
#include <system_error>
#include <filesystem>
#include <algorithm>
#include <charconv>
#include <optional>
#include <array>
#include <cmath>

// Exports are read back to be sent: a bigger one is taken from the command line
static constexpr std::size_t EXPORT_LIMIT = 1024UL * 1024 * 1024;

static x::net::Response failure(const int status, const std::string& text)
{
    return x::net::Response::json({{"error", text}}, status);
}

// A length in metres of the query, nullopt: not given
static std::optional<double> length_of(const x::net::Request& request, const std::string& name)
{
    const std::string text = request.parameter(name).value_or("");
    double value = 0.0;

    if (text.empty()) return std::nullopt;

    const std::from_chars_result result = std::from_chars(text.data(), text.data() + text.size(), value);

    if (result.ec != std::errc() || result.ptr != text.data() + text.size() || !std::isfinite(value) || !(value > 0))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, name + " is a length above 0, in metres");
    return value;
}

static xmesh::geometry::Vec3 point_of(const x::app::Value& value)
{
    if (!value.is_array() || value.size() != 3 || !std::ranges::all_of(value, [](const x::app::Value& v) {return v.is_number();}))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "a point is [x, y, z]");
    return {value[0].get<double>(), value[1].get<double>(), value[2].get<double>()};
}

xmesh::ui::Api::Api(const xmesh::project::Context& context)
: _context{context}
{ /* Nothing */ }

_nodiscard xmesh::project::Project xmesh::ui::Api::project_(const x::net::Request& request) const
{
    const std::string name = request.parameter("name").value_or("");

    // A name only: a path from the web never opens another folder
    if (!xmesh::project::valid_name(name))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "not a project name");
    return xmesh::project::open_project(this->_context.root(), name);
}

_nodiscard bool xmesh::ui::Api::busy_(std::string_view name) const
{
    if (!this->_job) return false;

    const x::app::JobState state = this->_job->status().state;

    return (state == x::app::JobState::Waiting || state == x::app::JobState::Running) && (name.empty() || name == this->_building);
}

_nodiscard x::net::Response xmesh::ui::Api::list_(void) const
{
    x::app::Value all = x::app::Value::array();

    for (const std::string& name: xmesh::project::list_projects(this->_context.root())) {
        // A damaged project is listed with its error, the others stay usable
        try {
            all.push_back(xmesh::project::summary_json(xmesh::project::summarize(xmesh::project::open_project(this->_context.root(), name), false)));
        } catch (const utils::exception::IException& e) {
            all.push_back({{"name", name}, {"error", e.info()}});
        }
    }
    return x::net::Response::json(all);
}

_nodiscard x::net::Response xmesh::ui::Api::show_(const x::net::Request& request) const
{
    x::app::Value shown = xmesh::project::summary_json(xmesh::project::summarize(this->project_(request), false));

    shown["markers"] = xmesh::vision::available(); // false: built without OpenCV, the page greys the method
    return x::net::Response::json(shown);
}

_nodiscard x::net::Response xmesh::ui::Api::model_(const x::net::Request& request) const
{
    const xmesh::project::Project project = this->project_(request);

    if (!project.hasModel()) return failure(404, "not built yet");
    // A coloured copy of the last comparison with that scan
    if (request.parameter("compare").has_value()) {
        const std::string other = request.parameter("compare").value_or("");

        if (!xmesh::project::valid_name(other)) return failure(400, "not a project name");

        const std::filesystem::path file = project.compareFolder() / (other + (request.parameter("missing") ? "-missing.ply" : ".ply"));

        if (!std::filesystem::is_regular_file(file)) return failure(404, "not compared yet");
        return {200, "model/gltf-binary", xmesh::io::write_glb(xmesh::io::load_mesh(file)), {}, {}};
    }
    // The centres of the splats, shown as a cloud of points
    if (request.parameter("splats").has_value()) {
        if (!project.hasSplats()) return failure(404, "no splats yet");

        const bool scaled = project.estimate().source != xmesh::scale::Source::None;

        return {200, "model/gltf-binary", xmesh::io::write_glb(xmesh::io::splat_points(project.loadSplats(), scaled)), {}, {}};
    }
    return {200, "model/gltf-binary", xmesh::io::write_glb(project.loadModel()), {}, {}};
}

_nodiscard x::net::Response xmesh::ui::Api::scale_(const x::net::Request& request)
{
    xmesh::project::Project project = this->project_(request);
    const x::app::Value body = x::app::Value::parse(request.body, nullptr, false);

    if (this->busy_(project.name())) return failure(409, "this project is being built");
    if (!body.is_object()) return failure(400, "a JSON object is needed");

    if (body.contains("marker") && body["marker"].is_number()) {
        const double side = body["marker"].get<double>();

        if (!project.hasModel()) {
            (void)xmesh::project::set_marker(project, side); // only declared: the next build reads it
        } else {
            // Reading the photos takes about a second each: a task, followed as a build is
            if (this->busy_("")) return failure(409, "another task is running");
            this->_job = xmesh::project::make_marker_job(project.folder(), side);
            this->_building = project.name();
            this->_kind = "marker";
            this->_job->start();
            return this->state_();
        }
    } else if (body.contains("segments") && body["segments"].is_array()) {
        std::vector<xmesh::scale::Segment> segments;

        for (const x::app::Value& entry: body["segments"]) {
            if (!entry.is_object() || !entry.contains("a") || !entry.contains("b") || !entry.contains("length") || !entry["length"].is_number())
                return failure(400, "a segment is {a, b, length}");
            segments.push_back({point_of(entry["a"]), point_of(entry["b"]), entry["length"].get<double>()});
        }
        (void)project.rescale(segments, xmesh::scale::Source::Distance);
    } else if (body.contains("reference") && body["reference"].is_string() && body.contains("corners") && body["corners"].is_array()) {
        std::vector<xmesh::geometry::Vec3> corners;

        for (const x::app::Value& corner: body["corners"])
            corners.push_back(point_of(corner));
        (void)project.rescale(xmesh::scale::reference_segments(corners, xmesh::scale::reference_named(body["reference"].get<std::string>())),
            xmesh::scale::Source::Reference);
    } else {
        return failure(400, "nothing to scale with");
    }
    return x::net::Response::json(xmesh::project::summary_json(xmesh::project::summarize(project, false)));
}

_nodiscard x::net::Response xmesh::ui::Api::measure_(const x::net::Request& request) const
{
    const xmesh::project::Project project = this->project_(request);
    const bool scaled = project.estimate().source != xmesh::scale::Source::None;

    if (request.method != "POST") {
        if (!project.hasModel()) return failure(404, "not built yet");

        const xmesh::mesh::Figures figures = xmesh::mesh::figures(project.loadModel());

        return x::net::Response::json({{"scaled", scaled}, {"open", !figures.volume}, {"lines", xmesh::mesh::figure_lines(figures, scaled)}});
    }

    const x::app::Value body = x::app::Value::parse(request.body, nullptr, false);
    std::vector<xmesh::geometry::Vec3> points;
    std::optional<xmesh::geometry::Vec3> height;

    if (!body.is_object() || !body.contains("points") || !body["points"].is_array()) return failure(400, "{points: [[x, y, z]...]} is needed");
    for (const x::app::Value& point: body["points"])
        points.push_back(point_of(point));
    if (body.contains("height") && !body["height"].is_null()) height = point_of(body["height"]);

    const std::vector<xmesh::mesh::Line> lines = xmesh::mesh::measure_lines(xmesh::mesh::measure(points, height), scaled);

    return x::net::Response::json({{"scaled", scaled}, {"lines", lines}});
}

_nodiscard x::net::Response xmesh::ui::Api::export_(const x::net::Request& request) const
{
    // "splat-ply": the splats as a PLY, the others are the mesh
    static constexpr std::array<std::string_view, 6> formats = {"glb", "obj", "ply", "stl", "splat", "splat-ply"};

    const xmesh::project::Project project = this->project_(request);
    const std::string format = request.parameter("format").value_or("glb");
    const std::string asked = request.parameter("unit").value_or(this->_context.settings.unit);
    std::optional<xmesh::io::Unit> unit;

    if (std::ranges::find(formats, format) == formats.end()) return failure(400, "format: glb, obj, ply, stl, splat or splat-ply");
    if (!asked.empty()) unit = xmesh::io::unit_named(asked);
    if (!project.hasModel()) return failure(404, "not built yet");

    // The exports of the web stay in their own folder of the project, emptied first
    const std::filesystem::path folder = project.folder() / "export";
    std::error_code error;

    std::filesystem::remove_all(folder, error);
    x::app::make_private_folder(folder);

    std::vector<std::filesystem::path> written;

    if (format.starts_with("splat")) {
        written = {folder / (project.name() + (format == "splat" ? ".splat" : "-splats.ply"))};
        xmesh::io::save_splats(project.loadSplats(), written.front(), true);
    } else {
        written = xmesh::io::save_mesh(project.loadModel(), folder / (project.name() + "." + format), unit, true);
    }

    std::filesystem::path file = written.front();

    // OBJ comes with its material and textures: one archive to download
    if (written.size() > 1) {
        std::vector<xmesh::capture::ZipFile> entries;

        for (const std::filesystem::path& part: written)
            entries.push_back({part.filename().string(), part});
        file = folder / (project.name() + ".zip");
        xmesh::capture::write_zip(file, entries);
    }

    std::optional<std::string> data = x::app::read_file(file, EXPORT_LIMIT);

    if (!data) return failure(500, "the export could not be read");
    return {200, "application/octet-stream", std::move(*data),
        {{"Content-Disposition", "attachment; filename=\"" + file.filename().string() + "\""}}, {}};
}

_nodiscard x::net::Response xmesh::ui::Api::state_(void) const
{
    if (!this->_job) return x::net::Response::json({{"project", ""}});

    x::app::Value value = x::app::job_json(this->_job->status());

    value["project"] = this->_building;
    value["kind"] = this->_kind;
    return x::net::Response::json(value);
}

_nodiscard x::net::Response xmesh::ui::Api::build_(const x::net::Request& request)
{
    const xmesh::project::Project project = this->project_(request);

    if (this->busy_("")) return failure(409, "another build is running");
    this->_job = xmesh::project::make_build_job(project.folder(), this->_context.settings);
    this->_building = project.name();
    this->_kind = "build";
    this->_job->start();
    return this->state_();
}

_nodiscard x::net::Response xmesh::ui::Api::splats_(const x::net::Request& request)
{
    const xmesh::project::Project project = this->project_(request);

    if (this->busy_("")) return failure(409, "another task is running");
    if (!project.hasModel()) return failure(404, "not built yet");
    this->_job = xmesh::project::make_splat_job(project.folder(), this->_context.settings);
    this->_building = project.name();
    this->_kind = "splats";
    this->_job->start();
    return this->state_();
}

_nodiscard x::net::Response xmesh::ui::Api::clean_(const x::net::Request& request)
{
    const xmesh::project::Project project = this->project_(request);
    const x::app::Value body = x::app::Value::parse(request.body, nullptr, false);

    if (this->busy_("")) return failure(409, "another task is running");
    if (body.is_discarded()) return failure(400, "a JSON object is needed");

    const xmesh::project::CleanRequest asked = xmesh::project::clean_request(body);

    if (asked.empty()) return failure(400, "no cleanup step asked");
    if (!project.hasModel()) return failure(404, "not built yet");
    this->_job = xmesh::project::make_clean_job(project.folder(), asked);
    this->_building = project.name();
    this->_kind = "clean";
    this->_job->start();
    return this->state_();
}

_nodiscard x::net::Response xmesh::ui::Api::merge_(const x::net::Request& request)
{
    const xmesh::project::Project project = this->project_(request);
    const std::string other = request.parameter("other").value_or("");

    if (this->busy_("")) return failure(409, "another task is running");
    if (!xmesh::project::valid_name(other)) return failure(400, "not a project name");

    const xmesh::project::Project added = xmesh::project::open_project(this->_context.root(), other);

    if (!project.hasModel() || !added.hasModel()) return failure(404, "both projects need a model");
    this->_job = xmesh::project::make_merge_job(project.folder(), added.folder());
    this->_building = project.name();
    this->_kind = "merge";
    this->_job->start();
    return this->state_();
}

_nodiscard x::net::Response xmesh::ui::Api::compare_(const x::net::Request& request)
{
    const xmesh::project::Project project = this->project_(request);
    const std::string other = request.parameter("other").value_or("");
    const std::optional<double> tolerance = length_of(request, "tolerance");

    if (this->busy_("")) return failure(409, "another task is running");
    if (!xmesh::project::valid_name(other)) return failure(400, "not a project name");

    const xmesh::project::Project second = xmesh::project::open_project(this->_context.root(), other);

    if (!project.hasModel() || !second.hasModel()) return failure(404, "both projects need a model");
    this->_job = xmesh::project::make_compare_job(project.folder(), second.folder(), tolerance);
    this->_building = project.name();
    this->_kind = "compare";
    this->_job->start();
    return this->state_();
}

_nodiscard x::net::Response xmesh::ui::Api::comparison_(const x::net::Request& request) const
{
    const xmesh::project::Project project = this->project_(request);
    const std::string other = request.parameter("other").value_or("");

    if (!xmesh::project::valid_name(other)) return failure(400, "not a project name");

    const std::optional<std::string> data = x::app::read_file(project.compareFolder() / (other + ".json"), EXPORT_LIMIT);

    if (!data) return failure(404, "not compared yet");
    return {200, "application/json", *data, {}, {}};
}

_nodiscard x::net::Response xmesh::ui::Api::plan_(const x::net::Request& request) const
{
    const xmesh::project::Project project = this->project_(request);
    const std::string format = request.parameter("format").value_or("svg");
    const std::optional<double> cut = length_of(request, "cut");

    if (format != "svg" && format != "pdf") return failure(400, "format: svg or pdf");
    if (!project.hasModel()) return failure(404, "not built yet");

    const xmesh::mesh::FloorPlan plan = xmesh::mesh::floor_plan(project.loadModel(), cut);

    return {200, format == "svg" ? "image/svg+xml" : "application/pdf",
        format == "svg" ? xmesh::io::write_plan_svg(plan) : xmesh::io::write_plan_pdf(plan),
        {{"Content-Disposition", "attachment; filename=\"" + project.name() + "-plan." + format + "\""}}, {}};
}

_nodiscard x::net::Response xmesh::ui::Api::revert_(const x::net::Request& request)
{
    const xmesh::project::Project project = this->project_(request);

    if (this->busy_(project.name())) return failure(409, "this project is being worked on");
    project.revert();
    return this->show_(request);
}

_nodiscard x::net::Response xmesh::ui::Api::route_(const x::net::Request& request)
{
    const bool get = request.method == "GET" || request.method == "HEAD";
    const bool post = request.method == "POST";

    if (get && request.path == "/api/projects") return this->list_();
    if (get && request.path == "/api/project") return this->show_(request);
    if (get && request.path == "/api/model") return this->model_(request);
    if (get && request.path == "/api/export") return this->export_(request);
    if (get && request.path == "/api/build") return this->state_();
    if (post && request.path == "/api/splats") return this->splats_(request);
    if (post && request.path == "/api/build") return this->build_(request);
    if (post && request.path == "/api/scale") return this->scale_(request);
    if ((get || post) && request.path == "/api/measure") return this->measure_(request);
    if (post && request.path == "/api/clean") return this->clean_(request);
    if (post && request.path == "/api/merge") return this->merge_(request);
    if (post && request.path == "/api/compare") return this->compare_(request);
    if (get && request.path == "/api/comparison") return this->comparison_(request);
    if (get && request.path == "/api/plan") return this->plan_(request);
    if (post && request.path == "/api/revert") return this->revert_(request);
    if (post && request.path == "/api/cancel") {
        if (this->_job) this->_job->cancel();
        return this->state_();
    }
    return failure(404, "no such request");
}

_nodiscard x::net::Response xmesh::ui::Api::handle(const x::net::Request& request)
{
    try {
        return this->route_(request);
    } catch (const utils::exception::IException& e) {
        return failure(400, e.info());
    } catch (const std::exception& e) {
        return failure(500, e.what());
    }
}
