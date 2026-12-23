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
##  @file machine.hpp

File Description:
##  Memory and graphics card of this computer: what a rebuild can use
\**************************************************************/

#ifndef XMESH_MACHINE_H
    #define XMESH_MACHINE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <cstdint>          // std::uint64_t
    #include <string>           // std::string

namespace xmesh::platform { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Machine {
    std::uint64_t memory = 0; // bytes, 0: unknown
    std::uint64_t available = 0;
    std::string gpu; // NVIDIA card with CUDA, empty: none found
    std::uint64_t gpuMemory = 0;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard xmesh::platform::Machine machine_info(void);
// Fills gpu and gpuMemory from nvidia-smi, left empty without it
void read_gpu(xmesh::platform::Machine& machine);

} // namespace end

#endif /* XMESH_MACHINE_H */
