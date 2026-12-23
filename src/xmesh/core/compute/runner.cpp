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
##  @file runner.cpp

File Description:
##  Import once, build (resumed from its checkpoint), export
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/compute/runner.hpp"
#include "xmesh/core/export/formats.hpp"
#include "xmesh/core/project/build.hpp"
#include <utility>

_nodiscard xmesh::compute::Builder xmesh::compute::make_builder(xmesh::project::Context context)
{
    return [context = std::move(context)](xmesh::compute::QueuedJob& job, const std::filesystem::path& capture,
        const xmesh::compute::Progress& progress, const std::stop_token& stop) -> std::filesystem::path {
        const std::filesystem::path root = context.root();

        if (job.project.empty()) {
            const std::filesystem::path name = job.name;
            const std::string wanted = name.extension() == ".xcap" ? name.stem().string() : job.name;
            const std::string free = xmesh::project::free_name(root, wanted);

            progress(0, 0, "import");
            (void)xmesh::project::import_project(root, free, capture);
            job.project = free;
            progress(0, 0, "import");
        }

        const std::filesystem::path folder = root / job.project;
        const std::unique_ptr<x::app::Job> build = xmesh::project::make_build_job(folder, context.settings,
            [&progress](const x::app::JobStatus& status) {progress(status.done, status.total, status.step);});

        {
            const std::stop_callback forward(stop, [&build]() {build->cancel();});

            build->run();
        }

        const x::app::JobStatus status = build->status();
        std::error_code ignored;

        // Sent back with the model, and says why when there is none
        (void)std::filesystem::copy_file(xmesh::project::Project(folder).logFile(),
            capture.parent_path() / (job.id + ".log"), std::filesystem::copy_options::overwrite_existing, ignored);

        if (status.state == x::app::JobState::Cancelled) return {};
        if (status.state == x::app::JobState::Failed)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Process, status.error);

        // Beside the captures: on the same disk as the results, so it can be moved there
        const std::filesystem::path model = capture.parent_path() / (job.id + ".glb");

        progress(0, 0, "export");
        (void)xmesh::io::save_mesh(xmesh::project::Project(folder).loadModel(), model, std::nullopt, true);
        return model;
    };
}
