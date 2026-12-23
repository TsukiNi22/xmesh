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
##  Memory from the Win32 API
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/platform/machine.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

_nodiscard xmesh::platform::Machine xmesh::platform::machine_info(void)
{
    xmesh::platform::Machine machine;
    MEMORYSTATUSEX status = {};

    status.dwLength = sizeof(status);
    if (GlobalMemoryStatusEx(&status) != 0) {
        machine.memory = status.ullTotalPhys;
        machine.available = status.ullAvailPhys;
    }
    xmesh::platform::read_gpu(machine);
    return machine;
}
