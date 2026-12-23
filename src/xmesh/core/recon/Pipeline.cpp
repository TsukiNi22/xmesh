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
##  @file Pipeline.cpp

File Description:
##  Process of each step, checkpoint of the finished ones
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/recon/Pipeline.hpp"
#include "x/app/process/Command.hpp"

static constexpr std::size_t TAIL = 2000; // characters of a failed program kept in the error

static std::string command_line(const xmesh::recon::Step& step)
{
    std::string line = step.program;

    for (const std::string& argument: step.arguments)
        line += " " + argument;
    return line;
}

_nodiscard int xmesh::recon::run_program(const xmesh::recon::Step& step, const std::stop_token& stop, const xmesh::recon::Output& output)
{
    x::app::Command command(step.program, step.arguments);
    std::string chunk;
    bool open = true;

    while (open) {
        open = command.read(chunk, std::chrono::milliseconds(200));
        if (!chunk.empty()) output(chunk);
        chunk.clear();
        if (stop.stop_requested()) {
            command.kill();
            break;
        }
    }
    return command.wait();
}

bool xmesh::recon::run_steps(const std::vector<xmesh::recon::Step>& steps, std::string_view inputs, x::app::JobControl& control,
    const xmesh::recon::Output& log, const xmesh::recon::Runner& runner)
{
    const x::app::Value& before = control.checkpoint();
    const bool same = before.is_object() && before.value("inputs", "") == inputs;
    const x::app::Value done = same ? before.value("done", x::app::Value::object()) : x::app::Value::object();
    x::app::Value next = {{"inputs", inputs}, {"done", x::app::Value::object()}};
    bool skipping = true;
    std::size_t index = 0;

    control.save(next);
    for (const xmesh::recon::Step& step: steps) {
        const std::string line = command_line(step);

        if (control.cancelled()) return false;
        control.progress(index++, steps.size(), step.name);
        skipping = skipping && done.value(step.name, "") == line && (step.output.empty() || std::filesystem::exists(step.output));
        if (!skipping) {
            std::string tail;
            const xmesh::recon::Output output = [&log, &tail](std::string_view text) {
                log(text);
                tail += text;
                if (tail.size() > TAIL) tail.erase(0, tail.size() - TAIL);
            };

            for (const std::filesystem::path& folder: step.folders)
                (void)std::filesystem::create_directories(folder);
            log("\n== " + step.name + ": " + line + "\n");

            const int code = runner(step, control.token(), output);

            if (control.cancelled()) return false;
            if (code != 0)
                throw utils::exception::ErrorException(utils::exception::InternalCode::Process,
                    step.name + " failed (code " + std::to_string(code) + "): " + tail);
            if (step.finish) step.finish();
            if (!step.output.empty() && !std::filesystem::exists(step.output))
                throw utils::exception::ErrorException(utils::exception::InternalCode::Crashed,
                    step.name + " ended without writing " + step.output.filename().string() + ": " + tail);
        }
        next["done"][step.name] = line;
        control.save(next);
    }
    control.progress(steps.size(), steps.size(), "done");
    return true;
}

_nodiscard xmesh::recon::Toolbox xmesh::recon::make_toolbox(const std::map<std::string, std::string>& configured,
    const std::vector<std::string>& splatArguments)
{
    xmesh::recon::Toolbox tools;

    for (const auto &[name, path]: configured)
        if (!path.empty()) tools.programs[name] = path;
    tools.splatArguments = splatArguments;

    // COLMAP 3.13 renamed the options of the features: its help tells which ones it knows
    x::app::CommandOptions options;
    options.timeout = std::chrono::seconds(5);

    const x::app::CommandResult help = x::app::run_command(tools.program("colmap"), {"feature_extractor", "-h"}, options);

    if (help.code == 0) tools.renamedOptions = help.output.find("FeatureExtraction.") != std::string::npos;
    return tools;
}
