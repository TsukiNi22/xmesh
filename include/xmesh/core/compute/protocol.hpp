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
##  @file protocol.hpp

File Description:
##  Names and limits of the compute link, shared by the node, its clients and the phone
\**************************************************************/

#ifndef XMESH_PROTOCOL_H
    #define XMESH_PROTOCOL_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #include <cstddef> // std::size_t
    #include <cstdint> // std::uint16_t, std::uint64_t

namespace xmesh::compute { // namespace start

//----------------------------------------------------------------//
/* DEFINE */
inline constexpr const char* APP = "xmesh"; // of the pairing transcript
inline constexpr int PROTOCOL = 1;
inline constexpr std::uint16_t DEFAULT_PORT = 47290;
inline constexpr std::uint64_t MAX_CAPTURE = 4294967295ULL; // bytes: a .xcap is a zip without zip64
inline constexpr std::size_t CHUNK = 1024 * 1024; // bytes sent at once
inline constexpr std::size_t MAX_BODY = 2 * CHUNK; // of a request or a binary message
inline constexpr std::size_t MAX_UNFINISHED = 8; // uploads of one device
inline constexpr std::size_t MAX_UNPAIRED_MESSAGE = 4096; // bytes of a message of a link not paired yet

} // namespace end

#endif /* XMESH_PROTOCOL_H */
