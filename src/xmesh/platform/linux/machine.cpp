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
##  @file machine.cpp

File Description:
##  Memory from /proc/meminfo
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/platform/machine.hpp"
#include <fstream>

_nodiscard xmesh::platform::Machine xmesh::platform::machine_info(void)
{
    xmesh::platform::Machine machine;
    std::ifstream file("/proc/meminfo");
    std::string key;
    std::uint64_t kibibytes = 0;
    std::string unit;

    while (file >> key >> kibibytes) {
        std::getline(file, unit);
        if (key == "MemTotal:") machine.memory = kibibytes * 1024;
        else if (key == "MemAvailable:") machine.available = kibibytes * 1024;
    }
    xmesh::platform::read_gpu(machine);
    return machine;
}
