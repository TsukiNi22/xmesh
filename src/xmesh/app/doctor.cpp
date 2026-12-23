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
##  @file doctor.cpp

File Description:
##  What is installed for the engines and what this computer can do
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/vision/vision.hpp"
#include "xmesh/platform/machine.hpp"
#include "xmesh/app/commands.hpp"
#include <filesystem>
#include <format>

static constexpr double GIBIBYTE = 1024.0 * 1024.0 * 1024.0;

// The program of the settings, else the one of the PATH
static std::optional<std::filesystem::path> located(const std::string& configured, const std::string& name)
{
    if (configured.empty()) return x::app::find_program(name);
    if (std::filesystem::is_regular_file(configured)) return std::filesystem::path(configured);
    return std::nullopt;
}

static x::app::CheckResult program(const std::string& configured, const std::string& name, const x::app::Health missing, const std::string& hint)
{
    const std::optional<std::filesystem::path> path = located(configured, name);

    if (path) return {x::app::Health::Ok, path->string(), ""};
    return {missing, "not found", hint};
}

_nodiscard std::vector<x::app::Finding> xmesh::app::diagnose(const xmesh::project::Context& context)
{
    const xmesh::project::Settings& settings = context.settings;
    const xmesh::platform::Machine machine = xmesh::platform::machine_info();
    x::app::Doctor doctor;

    doctor.add("projects", [&context]() {
        return x::app::CheckResult{x::app::Health::Ok, context.root().string(), ""};
    });
    doctor.add("colmap", [&settings]() {
        return program(settings.colmap, "colmap", x::app::Health::Failure, "install COLMAP (camera poses), see the README");
    });
    doctor.add("openmvs", [&settings]() {
        const x::app::Health missing = settings.engine == "openmvs" ? x::app::Health::Failure : x::app::Health::Warning;

        for (const char* name: {"InterfaceCOLMAP", "DensifyPointCloud", "ReconstructMesh", "RefineMesh", "TextureMesh"}) {
            const std::string configured = settings.openmvs.empty() ? "" : (std::filesystem::path(settings.openmvs) / name).string();

            if (!located(configured, name))
                return x::app::CheckResult{missing, std::string(name) + " not found", "install OpenMVS or set programs.openmvs to its folder"};
        }
        return x::app::CheckResult{x::app::Health::Ok, "5 programs", ""};
    });
    doctor.add("alicevision", [&settings]() {
        const x::app::Health missing = settings.engine == "alicevision" ? x::app::Health::Failure : x::app::Health::Warning;

        return program(settings.meshroom, "meshroom_batch", missing, "only for the alicevision engine");
    });
    doctor.add("brush", [&settings]() {
        return program(settings.brush, "brush", x::app::Health::Warning, "only to train gaussian splats");
    });
    doctor.add("ffmpeg", [&settings]() {
        return program(settings.ffmpeg, "ffmpeg", x::app::Health::Warning, "needed to import videos and to use a camera");
    });
    doctor.add("opencv", []() {
        if (xmesh::vision::available()) return x::app::CheckResult{x::app::Health::Ok, "built in", ""};
        return x::app::CheckResult{x::app::Health::Warning, "built without", "no printed markers, no blur score, no masks"};
    });
    doctor.add("gpu", [&settings, &machine]() {
        const x::app::Health missing = settings.engine == "colmap-dense" ? x::app::Health::Failure : x::app::Health::Warning;

        if (machine.gpu.empty()) return x::app::CheckResult{missing, "no NVIDIA card found", "a rebuild on the processor takes much longer"};
        return x::app::CheckResult{x::app::Health::Ok, std::format("{} ({:.0f} GiB)", machine.gpu, machine.gpuMemory / GIBIBYTE), ""};
    });
    doctor.add("memory", [&machine]() {
        const std::string detail = std::format("{:.0f} GiB, {:.0f} GiB free", machine.memory / GIBIBYTE, machine.available / GIBIBYTE);

        if (machine.memory > 0 && machine.memory < 8 * GIBIBYTE)
            return x::app::CheckResult{x::app::Health::Warning, detail, "use the preview quality"};
        return x::app::CheckResult{x::app::Health::Ok, detail, ""};
    });
    return doctor.run();
}
