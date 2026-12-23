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
##  @file Capture.cpp

File Description:
##  Manifest, photos and poses of a capture, and its .xcap archive
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/capture/Capture.hpp"
#include "x/app/settings/Document.hpp"
#include "xmesh/core/capture/zip.hpp"
#include "x/app/paths/files.hpp"
#include "x/app/text.hpp"
#include <algorithm>
#include <array>

static constexpr int FORMAT = 1;

static constexpr std::array<std::pair<xmesh::capture::Mode, std::string_view>, 4> MODES = {{
    {xmesh::capture::Mode::Object, "object"},
    {xmesh::capture::Mode::Place, "place"},
    {xmesh::capture::Mode::Import, "import"},
    {xmesh::capture::Mode::Turntable, "turntable"},
}};

_nodiscard std::string_view xmesh::capture::mode_name(const xmesh::capture::Mode mode)
{
    for (const auto &[value, name]: MODES)
        if (value == mode) return name;
    return "import";
}

_nodiscard xmesh::capture::Mode xmesh::capture::mode_named(std::string_view name)
{
    for (const auto &[value, known]: MODES)
        if (known == name) return value;
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
        "capture mode: object, place, import or turntable, not " + std::string(name));
}

_nodiscard bool xmesh::capture::is_photo(const std::filesystem::path& file)
{
    const std::string extension = x::app::lower(file.extension().string());

    return extension == ".jpg" || extension == ".jpeg" || extension == ".png";
}

_nodiscard std::vector<std::string> xmesh::capture::list_images(const xmesh::capture::Capture& capture)
{
    std::vector<std::string> images;
    std::error_code error;

    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(capture.images(), error))
        if (entry.is_regular_file() && xmesh::capture::is_photo(entry.path())) images.push_back(entry.path().filename().string());
    std::sort(images.begin(), images.end());
    return images;
}

_nodiscard xmesh::capture::Capture xmesh::capture::load_capture(const std::filesystem::path& folder)
{
    x::app::Document manifest(folder / "manifest.toml");
    xmesh::capture::Capture capture;

    if (!manifest.load()) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no capture in " + folder.string());
    if (manifest.get("format", 0) != FORMAT)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Codec, "capture of another version of xmesh: " + folder.string());
    capture.folder = folder;
    capture.mode = xmesh::capture::mode_named(manifest.get("mode", "import"));
    capture.name = manifest.get("name", "");
    capture.device = manifest.get("device", "");
    capture.created = manifest.get("created", "");
    return capture;
}

void xmesh::capture::save_capture(const xmesh::capture::Capture& capture)
{
    (void)std::filesystem::create_directories(capture.images());

    x::app::Document manifest(capture.folder / "manifest.toml");

    (void)manifest.load();
    manifest.set("format", FORMAT);
    manifest.set("mode", std::string(xmesh::capture::mode_name(capture.mode)));
    manifest.set("name", capture.name);
    manifest.set("device", capture.device);
    manifest.set("created", capture.created);
    manifest.save();
}

_nodiscard std::map<std::string, xmesh::geometry::Vec3> xmesh::capture::read_poses(const xmesh::capture::Capture& capture)
{
    std::map<std::string, xmesh::geometry::Vec3> poses;
    x::app::Document document(capture.folder / "poses.json");

    if (!document.load() || !document.values().contains("images")) return poses;
    for (const auto &[name, value]: document.values()["images"].items()) {
        const x::app::Value position = value.value("position", x::app::Value::array());

        // An entry without a position is an image where the tracking was lost
        if (position.size() != 3 || !position[0].is_number() || !position[1].is_number() || !position[2].is_number()) continue;
        poses[name] = {position[0].get<double>(), position[1].get<double>(), position[2].get<double>()};
    }
    return poses;
}

void xmesh::capture::write_poses(const xmesh::capture::Capture& capture, const std::map<std::string, xmesh::geometry::Vec3>& poses)
{
    x::app::Value images = x::app::Value::object();

    for (const auto &[name, position]: poses)
        images[name] = {{"position", {position.x, position.y, position.z}}};
    x::app::write_file(capture.folder / "poses.json", x::app::Value{{"images", images}}.dump(1));
}

void xmesh::capture::pack_capture(const xmesh::capture::Capture& capture, const std::filesystem::path& archive, const bool replace)
{
    std::vector<xmesh::capture::ZipFile> files = {{"manifest.toml", capture.folder / "manifest.toml"}};
    const std::vector<std::string> images = xmesh::capture::list_images(capture);

    if (!replace && std::filesystem::exists(archive))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "the file exists: " + archive.string());
    if (images.empty()) throw utils::exception::ErrorException(utils::exception::InternalCode::Empty, "no photo in " + capture.folder.string());
    for (const char* name: {"camera.json", "poses.json", "scale.json", "preview.ply"})
        if (std::filesystem::exists(capture.folder / name)) files.push_back({name, capture.folder / name});
    const std::filesystem::path background = capture.background();

    if (!background.empty()) files.push_back({background.filename().string(), background});
    for (const std::string& image: images) {
        files.push_back({"images/" + image, capture.images() / image});

        const std::string mask = image + ".png"; // the name COLMAP looks for
        if (std::filesystem::exists(capture.masks() / mask)) files.push_back({"masks/" + mask, capture.masks() / mask});
    }
    xmesh::capture::write_zip(archive, files);
}

static bool is_background(const std::string& name)
{
    return name == "background.jpg" || name == "background.jpeg" || name == "background.png";
}

_nodiscard std::filesystem::path xmesh::capture::Capture::background(void) const
{
    for (const char* name: {"background.jpg", "background.jpeg", "background.png"})
        if (std::filesystem::exists(this->folder / name)) return this->folder / name;
    return {};
}

// Only what a capture is made of comes out of an archive
static bool expected(const std::string& name)
{
    const std::filesystem::path path(name);
    const std::string parent = path.parent_path().generic_string();

    if (parent.empty()) {
        return name == "manifest.toml" || name == "camera.json" || name == "poses.json" || name == "scale.json"
            || name == "preview.ply" || is_background(name);
    }
    return (parent == "images" || parent == "masks") && xmesh::capture::is_photo(path);
}

_nodiscard xmesh::capture::Capture xmesh::capture::unpack_capture(const std::filesystem::path& archive, const std::filesystem::path& folder)
{
    if (std::filesystem::exists(folder) && !std::filesystem::is_empty(folder))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "the folder is not empty: " + folder.string());

    const std::vector<xmesh::capture::ZipEntry> entries = xmesh::capture::read_zip(archive);

    for (const xmesh::capture::ZipEntry& entry: entries)
        if (!expected(entry.name))
            throw utils::exception::ErrorException(utils::exception::InternalCode::Codec, "not a capture, it holds " + entry.name);

    const bool created = !std::filesystem::exists(folder);

    try {
        (void)std::filesystem::create_directories(folder / "images");
        (void)std::filesystem::create_directories(folder / "masks");
        for (const xmesh::capture::ZipEntry& entry: entries)
            xmesh::capture::extract_zip(archive, entry, folder / entry.name);
        return xmesh::capture::load_capture(folder);
    } catch (...) {
        // The folder was empty or missing: all it holds is ours
        std::error_code ignored;
        for (const char* name: {"images", "masks", "manifest.toml", "camera.json", "poses.json", "scale.json",
            "preview.ply", "background.jpg", "background.jpeg", "background.png"})
            (void)std::filesystem::remove_all(folder / name, ignored);
        if (created) (void)std::filesystem::remove(folder, ignored);
        throw;
    }
}
