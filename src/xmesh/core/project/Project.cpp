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
##  @file Project.cpp

File Description:
##  project.json, and the model with its transform
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/project/Project.hpp"
#include "xmesh/core/export/formats.hpp"
#include "x/app/system.hpp"
#include <algorithm>
#include <cctype>
#include <ctime>
#include <array>

[[noreturn]] static void refuse(const utils::exception::InternalCode code, const std::string& why)
{
    throw utils::exception::ErrorException(code, why);
}

_nodiscard std::string xmesh::project::timestamp(void)
{
    const std::tm time = x::app::local_time(std::time(nullptr));
    char text[24] = {};

    (void)std::strftime(text, sizeof(text), "%Y-%m-%d %H:%M:%S", &time);
    return text;
}

xmesh::project::Project::Project(const std::filesystem::path& folder)
: _folder{folder}, _document{folder / "project.json"}
{
    if (!this->_document.load()) refuse(utils::exception::InternalCode::Read, "no project in " + folder.string());
}

_nodiscard xmesh::recon::Workspace xmesh::project::Project::workspace(void) const
{
    return {this->captureFolder() / "images", this->captureFolder() / "masks", this->workFolder()};
}

_nodiscard xmesh::geometry::Similarity xmesh::project::Project::transform(void) const
{
    xmesh::geometry::Similarity transform;
    const std::vector<double> rotation = this->_document.get("transform.rotation", std::vector<double>{});
    const std::vector<double> translation = this->_document.get("transform.translation", std::vector<double>{});

    transform.scale = this->_document.get("transform.scale", 1.0);
    if (rotation.size() == 9)
        for (std::size_t i = 0; i < 9; ++i)
            transform.rotation.m[i / 3][i % 3] = rotation[i];
    if (translation.size() == 3) transform.translation = {translation[0], translation[1], translation[2]};
    return transform;
}

_nodiscard xmesh::scale::Estimate xmesh::project::Project::estimate(void) const
{
    xmesh::scale::Estimate estimate;

    estimate.source = xmesh::scale::source_named(this->_document.get("scale.source", "unscaled"));
    estimate.factor = this->_document.get("transform.scale", 1.0);
    estimate.residual = this->_document.get("scale.residual", 0.0);
    estimate.measures = this->_document.get("scale.measures", std::size_t{0});
    estimate.warnings = this->_document.get("scale.warnings", std::vector<std::string>{});
    return estimate;
}

void xmesh::project::Project::setTransform(const xmesh::geometry::Similarity& transform, const xmesh::scale::Estimate& estimate)
{
    std::vector<double> rotation;

    for (const std::array<double, 3>& row: transform.rotation.m)
        rotation.insert(rotation.end(), row.begin(), row.end());
    this->_document.set("transform.scale", transform.scale);
    this->_document.set("transform.rotation", rotation);
    this->_document.set("transform.translation", std::vector<double>{transform.translation.x, transform.translation.y, transform.translation.z});
    this->_document.set("scale.source", std::string(xmesh::scale::source_name(estimate.source)));
    this->_document.set("scale.residual", estimate.residual);
    this->_document.set("scale.measures", estimate.measures);
    this->_document.set("scale.warnings", estimate.warnings);
    this->_document.save();
}

void xmesh::project::Project::setFactor(const double factor, const xmesh::scale::Estimate& estimate)
{
    xmesh::geometry::Similarity transform = this->transform();

    transform.translation = transform.translation * (factor / transform.scale);
    transform.scale = factor;
    this->setTransform(transform, estimate);
}

xmesh::scale::Estimate xmesh::project::Project::rescale(std::span<const xmesh::scale::Segment> segments, const xmesh::scale::Source source)
{
    std::optional<xmesh::scale::Estimate> estimate = xmesh::scale::from_segments(segments, source);

    if (!estimate) refuse(utils::exception::InternalCode::InvalidArgument, "a measure needs two points apart and a length above 0");
    // The segments are on the shown model: their factor comes on top of the current one
    estimate->factor *= this->transform().scale;
    this->setFactor(estimate->factor, *estimate);
    return *estimate;
}

_nodiscard xmesh::mesh::Mesh xmesh::project::Project::loadModel(void) const
{
    if (!this->hasModel()) refuse(utils::exception::InternalCode::Read, "the model of " + this->name() + " is not built yet");

    xmesh::mesh::Mesh mesh = xmesh::io::load_mesh(this->edited() ? this->editedFile() : this->modelFile());

    xmesh::mesh::transform(mesh, this->transform());
    mesh.scaled = this->estimate().source != xmesh::scale::Source::None;
    return mesh;
}

_nodiscard std::vector<xmesh::io::Splat> xmesh::project::Project::loadSplats(void) const
{
    if (!this->hasSplats()) refuse(utils::exception::InternalCode::Read, "the splats of " + this->name() + " are not trained yet");

    std::vector<xmesh::io::Splat> splats = xmesh::io::load_splats(this->splatFile());

    xmesh::io::move_splats(splats, this->transform());
    return splats;
}

void xmesh::project::Project::saveModel(const xmesh::mesh::Mesh& mesh) const
{
    const std::filesystem::path folder = this->modelFile().parent_path();

    this->revert(); // edits of the previous model
    (void)std::filesystem::remove_all(folder); // the textures of a previous model
    (void)std::filesystem::create_directories(folder);

    // Written without unit: the transform is applied on load, not here
    xmesh::mesh::Mesh raw = mesh;
    raw.scaled = false;
    (void)xmesh::io::save_mesh(raw, this->modelFile(), std::nullopt, true);
}

void xmesh::project::Project::saveEdited(const xmesh::mesh::Mesh& mesh) const
{
    const std::filesystem::path folder = this->editedFile().parent_path();
    const std::filesystem::path next = this->_folder / "edited.new";
    xmesh::mesh::Mesh raw = mesh;

    // Stored like the model of the engines: a later change of scale applies to both
    xmesh::mesh::transform(raw, inverse(this->transform()));
    raw.scaled = false;

    // Written aside first: the previous edit stays when the disk is full
    (void)std::filesystem::remove_all(next);
    (void)std::filesystem::create_directories(next);
    (void)xmesh::io::save_mesh(raw, next / this->editedFile().filename(), std::nullopt, true);
    this->revert();
    std::filesystem::rename(next, folder);
}

_nodiscard bool xmesh::project::valid_name(std::string_view name)
{
    return !name.empty() && name.size() <= 64 && name.front() != '.'
        && std::all_of(name.begin(), name.end(), [](const char c) {
            return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '-' || c == '_' || c == '.';
        });
}

_nodiscard xmesh::project::Project xmesh::project::create_project(const std::filesystem::path& root, const std::string& name,
    const xmesh::capture::Mode mode)
{
    const std::filesystem::path folder = root / name;

    if (!xmesh::project::valid_name(name))
        refuse(utils::exception::InternalCode::InvalidArgument, "project name: letters, digits, '-', '_' and '.', not " + name);
    if (std::filesystem::exists(folder)) refuse(utils::exception::InternalCode::InvalidArgument, "the project exists: " + name);
    (void)std::filesystem::create_directories(folder);

    xmesh::capture::Capture capture;
    capture.folder = folder / "capture";
    capture.mode = mode;
    capture.name = name;
    capture.created = xmesh::project::timestamp();
    xmesh::capture::save_capture(capture);

    x::app::Document document(folder / "project.json");
    document.set("format", 1);
    document.set("created", capture.created);
    document.save();
    return xmesh::project::Project(folder);
}

_nodiscard std::string xmesh::project::free_name(const std::filesystem::path& root, const std::string& wanted)
{
    const std::string base = xmesh::project::valid_name(wanted) ? wanted.substr(0, 56) : "scan";
    std::string name = base;

    for (std::size_t i = 2; std::filesystem::exists(root / name); ++i)
        name = base + "-" + std::to_string(i);
    return name;
}

_nodiscard xmesh::project::Project xmesh::project::import_project(const std::filesystem::path& root, const std::string& name,
    const std::filesystem::path& archive)
{
    const std::filesystem::path folder = root / name;

    if (!xmesh::project::valid_name(name))
        refuse(utils::exception::InternalCode::InvalidArgument, "project name: letters, digits, '-', '_' and '.', not " + name);
    if (std::filesystem::exists(folder)) refuse(utils::exception::InternalCode::InvalidArgument, "the project exists: " + name);
    (void)std::filesystem::create_directories(folder);
    try {
        const xmesh::capture::Capture capture = xmesh::capture::unpack_capture(archive, folder / "capture");
        x::app::Document document(folder / "project.json");

        document.set("format", 1);
        document.set("created", capture.created.empty() ? xmesh::project::timestamp() : capture.created);
        document.save();
    } catch (...) {
        std::error_code ignored;

        (void)std::filesystem::remove_all(folder, ignored); // nothing half imported stays
        throw;
    }
    return xmesh::project::Project(folder);
}

_nodiscard xmesh::project::Project xmesh::project::open_project(const std::filesystem::path& root, const std::string& name)
{
    if (xmesh::project::valid_name(name) && std::filesystem::exists(root / name / "project.json"))
        return xmesh::project::Project(root / name);
    return xmesh::project::Project(std::filesystem::path(name));
}

_nodiscard std::vector<std::string> xmesh::project::list_projects(const std::filesystem::path& root)
{
    std::vector<std::string> names;
    std::error_code error;

    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(root, error))
        if (entry.is_directory() && std::filesystem::exists(entry.path() / "project.json")) names.push_back(entry.path().filename().string());
    std::sort(names.begin(), names.end());
    return names;
}

void xmesh::project::remove_project(const std::filesystem::path& root, const std::string& name)
{
    const std::filesystem::path folder = root / name;

    if (!xmesh::project::valid_name(name) || !std::filesystem::exists(folder / "project.json"))
        refuse(utils::exception::InternalCode::Read, "no such project: " + name);
    (void)std::filesystem::remove_all(folder);
}
