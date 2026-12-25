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
##  @file progress.cpp

File Description:
##  Build and capture followed on the terminal
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/capture/record.hpp"
#include "xmesh/core/project/build.hpp"
#include "xmesh/platform/camera.hpp"
#include "xmesh/ui/Interrupt.hpp"
#include "xmesh/ui/tty/tty.hpp"
#include <functional>
#include <iostream>
#include <chrono>
#include <thread>

// Shows the steps of a job until it ends, Ctrl+C stops it. false: not done
static bool follow(const std::function<std::unique_ptr<x::app::Job>(x::app::JobListener)>& make, const std::filesystem::path& log,
    const std::string& again)
{
    std::string shown;
    const x::app::JobListener listener = [&shown](const x::app::JobStatus& status) {
        if (status.step.empty() || status.step == shown) return;
        shown = status.step;
        std::cout << "[" << status.done << "/" << status.total << "] " << status.step << std::endl;
    };
    const std::unique_ptr<x::app::Job> job = make(listener);
    const xmesh::ui::Interrupt interrupt;

    if (!log.empty()) std::cout << "log: " << log.string() << std::endl;
    job->start();
    while (job->status().state == x::app::JobState::Waiting || job->status().state == x::app::JobState::Running) {
        if (interrupt.asked()) job->cancel();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    const x::app::JobState state = job->wait();

    if (state == x::app::JobState::Done) return true;
    // The engines get the Ctrl+C too: their failure is the interruption
    if (interrupt.asked()) std::cerr << "stopped: " << again << std::endl;
    else std::cerr << "failed: " << job->status().error << std::endl;
    return false;
}

_nodiscard bool xmesh::ui::run_build(const xmesh::project::Context& context, const xmesh::project::Project& project,
    const xmesh::project::Settings& settings)
{
    (void)context;
    return follow([&project, &settings](x::app::JobListener listener) {
        return xmesh::project::make_build_job(project.folder(), settings, std::move(listener));
    }, project.logFile(), "build again to resume");
}

_nodiscard bool xmesh::ui::run_splats(const xmesh::project::Context& context, const xmesh::project::Project& project,
    const xmesh::project::Settings& settings)
{
    (void)context;
    return follow([&project, &settings](x::app::JobListener listener) {
        return xmesh::project::make_splat_job(project.folder(), settings, std::move(listener));
    }, project.logFile(), "train the splats again to start over");
}

_nodiscard bool xmesh::ui::run_marker(const xmesh::project::Project& project, const double millimetres)
{
    return follow([&project, millimetres](x::app::JobListener listener) {
        return xmesh::project::make_marker_job(project.folder(), millimetres, std::move(listener));
    }, {}, "the scale is unchanged");
}

std::size_t xmesh::ui::run_capture(const xmesh::project::Context& context, const xmesh::project::Project& project,
    const std::string& device, const double interval, const std::size_t count)
{
    const std::string asked = device.empty() ? context.settings.cameraDevice : device;
    const xmesh::ui::Interrupt interrupt;
    xmesh::capture::RecordOptions options;
    std::string chosen = asked;

    if (chosen.empty()) {
        const std::vector<xmesh::platform::Camera> cameras = xmesh::platform::list_cameras(context.ffmpeg());

        if (cameras.empty()) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no camera found");
        chosen = cameras.front().device;
    }
    options.ffmpeg = context.ffmpeg();
    options.input = xmesh::platform::camera_input(chosen);
    options.interval = interval;
    options.count = count;
    options.stop = interrupt.token();
    std::cout << "REC  camera " << chosen << " is recording: " << count << " photos, one every " << interval << " s, Ctrl+C stops" << std::endl;

    const std::size_t added = xmesh::capture::record(project.capture(), options,
        [count](const std::size_t taken) {std::cout << "REC  " << taken << "/" << count << std::endl;});

    std::cout << "camera off, " << added << " photos added" << std::endl;
    return added;
}
