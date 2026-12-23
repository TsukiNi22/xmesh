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
##  @file file_piece.cpp

File Description:
##  One bounded read, whatever the size of the file
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/compute/file_piece.hpp"
#include "xmesh/core/compute/protocol.hpp"
#include <algorithm>
#include <fstream>

[[noreturn]] static void refuse(const utils::exception::InternalCode code, const std::string& reason)
{
    throw utils::exception::ErrorException(code, reason);
}

_nodiscard xmesh::compute::FilePiece xmesh::compute::read_piece(const std::filesystem::path& file, const std::uint64_t offset)
{
    std::error_code error;
    const std::uint64_t size = std::filesystem::file_size(file, error);

    if (error) refuse(utils::exception::InternalCode::Read, "file not readable");
    if (offset > size) refuse(utils::exception::InternalCode::InvalidArgument, "offset past the end of the file");

    xmesh::compute::FilePiece piece{size, std::string(static_cast<std::size_t>(std::min<std::uint64_t>(size - offset,
        xmesh::compute::CHUNK)), '\0')};
    std::ifstream stream(file, std::ios::binary);

    stream.seekg(static_cast<std::streamoff>(offset));
    stream.read(piece.data.data(), static_cast<std::streamsize>(piece.data.size()));
    if (!stream) refuse(utils::exception::InternalCode::Read, "file not readable");
    return piece;
}
