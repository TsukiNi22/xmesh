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
##  @file file_piece.hpp

File Description:
##  A piece of a file sent to a client
\**************************************************************/

#ifndef XMESH_FILE_PIECE_H
    #define XMESH_FILE_PIECE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <filesystem>      // std::filesystem::path
    #include <cstdint>         // std::uint64_t
    #include <string>          // std::string

namespace xmesh::compute { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct FilePiece {
    std::uint64_t size = 0; // of the whole file
    std::string data; // from the offset, CHUNK bytes at most
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Empty data at the end of the file. Throws InvalidArgument: offset past the end. Throws Read
_nodiscard xmesh::compute::FilePiece read_piece(const std::filesystem::path& file, const std::uint64_t offset);

} // namespace end

#endif /* XMESH_FILE_PIECE_H */
