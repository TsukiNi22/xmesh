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
##  @file zip.hpp

File Description:
##  Zip archive with stored entries only, the container of a .xcap file
\**************************************************************/

#ifndef XMESH_ZIP_H
    #define XMESH_ZIP_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <string_view>     // std::string_view
    #include <filesystem>      // std::filesystem::path
    #include <cstdint>         // std::uint32_t, std::uint64_t
    #include <string>          // std::string
    #include <vector>          // std::vector

namespace xmesh::capture { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct ZipFile {
    std::string name; // in the archive, with '/'
    std::filesystem::path file; // on the disk
};

struct ZipEntry {
    std::string name;
    std::uint64_t header = 0; // offset of the local header
    std::uint32_t size = 0;
    std::uint32_t crc = 0;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard std::uint32_t crc32(std::string_view data, const std::uint32_t previous = 0);
// Relative, no "..", no '\' and no control character
_nodiscard bool safe_name(std::string_view name);

// Throws Write, or Codec: more than 4 GiB or 65535 entries (no zip64). Nothing is left on failure
void write_zip(const std::filesystem::path& archive, const std::vector<xmesh::capture::ZipFile>& files);
// Throws Read, or Codec: not a zip, compressed or encrypted entry, unsafe or repeated name
_nodiscard std::vector<xmesh::capture::ZipEntry> read_zip(const std::filesystem::path& archive);
// Streams an entry into `target`, checked against its CRC. Throws Read, Write or Codec
void extract_zip(const std::filesystem::path& archive, const xmesh::capture::ZipEntry& entry, const std::filesystem::path& target);

} // namespace end

#endif /* XMESH_ZIP_H */
