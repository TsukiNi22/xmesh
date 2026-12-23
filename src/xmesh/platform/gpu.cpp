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
##  @file gpu.cpp

File Description:
##  NVIDIA card as nvidia-smi describes it
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/platform/machine.hpp"
#include "x/app/process/Command.hpp"
#include <charconv>

void xmesh::platform::read_gpu(xmesh::platform::Machine& machine)
{
    x::app::CommandOptions options;
    options.errors = x::app::ErrorOutput::Dropped;

    const x::app::CommandResult result = x::app::run_command("nvidia-smi",
        {"--query-gpu=name,memory.total", "--format=csv,noheader,nounits"}, options);

    if (result.code != 0) return;

    // First card only: "<name>, <MiB>"
    const std::string line = result.output.substr(0, result.output.find('\n'));
    const std::size_t comma = line.rfind(", ");
    std::uint64_t mebibytes = 0;

    if (comma == std::string::npos) return;
    machine.gpu = line.substr(0, comma);
    if (std::from_chars(line.data() + comma + 2, line.data() + line.size(), mebibytes).ec == std::errc())
        machine.gpuMemory = mebibytes * 1024 * 1024;
}
