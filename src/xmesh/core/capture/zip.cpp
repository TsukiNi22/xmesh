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
##  @file zip.cpp

File Description:
##  Stored zip writer and checked reader, streamed: a capture does not fit in memory
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/capture/zip.hpp"
#include <algorithm>
#include <fstream>
#include <array>
#include <set>

[[noreturn]] static void fail(const utils::exception::InternalCode code, const std::string& why)
{
    throw utils::exception::ErrorException(code, why);
}

namespace {

constexpr std::uint32_t LOCAL = 0x04034b50;
constexpr std::uint32_t CENTRAL = 0x02014b50;
constexpr std::uint32_t END = 0x06054b50;
constexpr std::uint64_t LIMIT = 0xFFFFFFFEULL;
constexpr std::size_t BLOCK = 1 << 16;

std::array<std::uint32_t, 256> make_table(void)
{
    std::array<std::uint32_t, 256> table = {};

    for (std::uint32_t i = 0; i < 256; ++i) {
        std::uint32_t value = i;

        for (int bit = 0; bit < 8; ++bit)
            value = (value >> 1) ^ ((value & 1U) != 0 ? 0xEDB88320U : 0U);
        table[i] = value;
    }
    return table;
}

void put(std::string& out, const std::uint32_t value, const int bytes)
{
    for (int i = 0; i < bytes; ++i)
        out.push_back(static_cast<char>((value >> (8 * i)) & 0xFFU));
}

std::uint32_t get(std::string_view data, const std::size_t offset, const int bytes)
{
    std::uint32_t value = 0;

    if (offset + static_cast<std::size_t>(bytes) > data.size()) fail(utils::exception::InternalCode::Codec, "zip: truncated");
    for (int i = 0; i < bytes; ++i)
        value |= static_cast<std::uint32_t>(static_cast<unsigned char>(data[offset + static_cast<std::size_t>(i)])) << (8 * i);
    return value;
}

std::string read_at(std::ifstream& stream, const std::uint64_t offset, const std::size_t size)
{
    std::string data(size, '\0');

    stream.seekg(static_cast<std::streamoff>(offset));
    stream.read(data.data(), static_cast<std::streamsize>(size));
    if (!stream) fail(utils::exception::InternalCode::Codec, "zip: truncated");
    return data;
}

// Size and CRC of a file, then the same bytes are written after the header
std::pair<std::uint64_t, std::uint32_t> measure(const std::filesystem::path& file)
{
    std::ifstream stream(file, std::ios::binary);
    std::string block(BLOCK, '\0');
    std::uint64_t size = 0;
    std::uint32_t crc = 0;

    if (!stream) fail(utils::exception::InternalCode::Read, "can't read " + file.string());
    while (stream.read(block.data(), BLOCK) || stream.gcount() > 0) {
        const std::size_t count = static_cast<std::size_t>(stream.gcount());

        crc = xmesh::capture::crc32(std::string_view(block.data(), count), crc);
        size += count;
    }
    return {size, crc};
}

void write_entries(std::ofstream& out, const std::vector<xmesh::capture::ZipFile>& files)
{
    std::string central;
    std::uint64_t offset = 0;

    for (const xmesh::capture::ZipFile& entry: files) {
        const auto [size, crc] = measure(entry.file);
        std::string header;

        if (!xmesh::capture::safe_name(entry.name)) fail(utils::exception::InternalCode::Codec, "zip: unsafe name " + entry.name);
        if (size > LIMIT || offset + size + 30 + entry.name.size() > LIMIT) fail(utils::exception::InternalCode::Codec, "zip: more than 4 GiB");
        put(header, LOCAL, 4);
        put(header, 20, 2);     // version needed
        put(header, 0x0800, 2); // UTF-8 names
        put(header, 0, 2);      // stored
        put(header, 0, 2);      // time
        put(header, 0x21, 2);   // date: 1980-01-01, the archive does not depend on the day
        put(header, crc, 4);
        put(header, static_cast<std::uint32_t>(size), 4);
        put(header, static_cast<std::uint32_t>(size), 4);
        put(header, static_cast<std::uint32_t>(entry.name.size()), 2);
        put(header, 0, 2);
        header += entry.name;
        out << header;
        if (size > 0) {
            std::ifstream stream(entry.file, std::ios::binary);
            out << stream.rdbuf();
        }
        if (!out || static_cast<std::uint64_t>(out.tellp()) != offset + header.size() + size)
            fail(utils::exception::InternalCode::Write, "zip: can't add " + entry.name);

        put(central, CENTRAL, 4);
        put(central, 20, 2); // made by
        central.append(header, 4, 26);
        put(central, 0, 2); // comment
        put(central, 0, 2); // disk
        put(central, 0, 2); // internal attributes
        put(central, 0, 4); // external attributes
        put(central, static_cast<std::uint32_t>(offset), 4);
        central += entry.name;
        offset += header.size() + size;
    }

    std::string end;

    put(end, END, 4);
    put(end, 0, 4); // disks
    put(end, static_cast<std::uint32_t>(files.size()), 2);
    put(end, static_cast<std::uint32_t>(files.size()), 2);
    put(end, static_cast<std::uint32_t>(central.size()), 4);
    put(end, static_cast<std::uint32_t>(offset), 4);
    put(end, 0, 2);
    out << central << end;
    out.flush();
    if (!out) fail(utils::exception::InternalCode::Write, "zip: can't finish the archive");
}

} // namespace

_nodiscard std::uint32_t xmesh::capture::crc32(std::string_view data, const std::uint32_t previous)
{
    static const std::array<std::uint32_t, 256> table = make_table();
    std::uint32_t crc = ~previous;

    for (const char c: data)
        crc = (crc >> 8) ^ table[(crc ^ static_cast<unsigned char>(c)) & 0xFFU];
    return ~crc;
}

_nodiscard bool xmesh::capture::safe_name(std::string_view name)
{
    if (name.empty() || name.size() > 255 || name.front() == '/') return false;
    if (std::any_of(name.begin(), name.end(), [](const char c) {return static_cast<unsigned char>(c) < 0x20 || c == '\\' || c == ':';})) return false;

    std::size_t start = 0;

    while (start <= name.size()) {
        const std::size_t end = std::min(name.find('/', start), name.size());
        const std::string_view part = name.substr(start, end - start);

        if (part.empty() || part == "." || part == "..") return false;
        start = end + 1;
    }
    return true;
}

void xmesh::capture::write_zip(const std::filesystem::path& archive, const std::vector<xmesh::capture::ZipFile>& files)
{
    const std::filesystem::path partial = archive.string() + ".part";

    if (files.size() > 0xFFFE) fail(utils::exception::InternalCode::Codec, "zip: too many files");
    try {
        std::ofstream out(partial, std::ios::binary | std::ios::trunc);

        if (!out) fail(utils::exception::InternalCode::Write, "can't write " + partial.string());
        write_entries(out, files);
        out.close();
        std::filesystem::rename(partial, archive);
    } catch (...) {
        std::error_code ignored;
        (void)std::filesystem::remove(partial, ignored);
        throw;
    }
}

_nodiscard std::vector<xmesh::capture::ZipEntry> xmesh::capture::read_zip(const std::filesystem::path& archive)
{
    std::ifstream stream(archive, std::ios::binary | std::ios::ate);
    std::vector<xmesh::capture::ZipEntry> entries;
    std::set<std::string> names;

    if (!stream) fail(utils::exception::InternalCode::Read, "can't read " + archive.string());

    const std::uint64_t size = static_cast<std::uint64_t>(stream.tellg());
    if (size < 22 || size > LIMIT) fail(utils::exception::InternalCode::Codec, "not a zip archive: " + archive.string());

    // The end record is at the end, before a comment of 64 KiB at most
    const std::size_t tail = static_cast<std::size_t>(std::min<std::uint64_t>(size, 22 + 0xFFFF));
    const std::string last = read_at(stream, size - tail, tail);
    const std::size_t found = last.rfind("PK\x05\x06");
    if (found == std::string::npos) fail(utils::exception::InternalCode::Codec, "not a zip archive: " + archive.string());

    const std::uint32_t count = get(last, found + 10, 2);
    const std::uint32_t length = get(last, found + 12, 4);
    const std::uint32_t start = get(last, found + 16, 4);
    if (static_cast<std::uint64_t>(start) + length > size) fail(utils::exception::InternalCode::Codec, "zip: central directory out of the file");

    const std::string central = read_at(stream, start, length);
    std::size_t at = 0;
    std::uint64_t total = 0; // stored entries: together never more than the archive

    for (std::uint32_t i = 0; i < count; ++i) {
        if (get(central, at, 4) != CENTRAL) fail(utils::exception::InternalCode::Codec, "zip: central directory");

        const std::uint32_t flags = get(central, at + 8, 2);
        const std::uint32_t method = get(central, at + 10, 2);
        const std::uint32_t name = get(central, at + 28, 2);
        xmesh::capture::ZipEntry entry;

        entry.crc = get(central, at + 16, 4);
        entry.size = get(central, at + 24, 4);
        entry.header = get(central, at + 42, 4);
        if (at + 46 + name > central.size()) fail(utils::exception::InternalCode::Codec, "zip: truncated name");
        entry.name = central.substr(at + 46, name);
        at += 46 + name + get(central, at + 30, 2) + get(central, at + 32, 2);
        if (entry.name.ends_with('/')) continue; // a folder
        if ((flags & 1U) != 0 || method != 0)
            fail(utils::exception::InternalCode::Codec, "zip: only stored entries are read");
        if (!xmesh::capture::safe_name(entry.name) || !names.insert(entry.name).second)
            fail(utils::exception::InternalCode::Codec, "zip: unsafe or repeated name " + entry.name);
        if (entry.header + 30 + entry.size > size) fail(utils::exception::InternalCode::Codec, "zip: entry out of the file");
        total += entry.size;
        if (total > size) fail(utils::exception::InternalCode::Codec, "zip: entries share their content");
        entries.push_back(std::move(entry));
    }
    return entries;
}

void xmesh::capture::extract_zip(const std::filesystem::path& archive, const xmesh::capture::ZipEntry& entry, const std::filesystem::path& target)
{
    std::ifstream stream(archive, std::ios::binary);
    if (!stream) fail(utils::exception::InternalCode::Read, "can't read " + archive.string());

    const std::string header = read_at(stream, entry.header, 30);
    if (get(header, 0, 4) != LOCAL) fail(utils::exception::InternalCode::Codec, "zip: local header of " + entry.name);

    std::ofstream out(target, std::ios::binary | std::ios::trunc);
    std::string block(BLOCK, '\0');
    std::uint64_t left = entry.size;
    std::uint32_t crc = 0;

    if (!out) fail(utils::exception::InternalCode::Write, "can't write " + target.string());
    stream.seekg(static_cast<std::streamoff>(entry.header + 30 + get(header, 26, 2) + get(header, 28, 2)));
    while (left > 0) {
        const std::size_t count = static_cast<std::size_t>(std::min<std::uint64_t>(left, BLOCK));

        stream.read(block.data(), static_cast<std::streamsize>(count));
        if (!stream) fail(utils::exception::InternalCode::Codec, "zip: truncated entry " + entry.name);
        out.write(block.data(), static_cast<std::streamsize>(count));
        crc = xmesh::capture::crc32(std::string_view(block.data(), count), crc);
        left -= count;
    }
    out.close();
    if (!out) fail(utils::exception::InternalCode::Write, "can't write " + target.string());
    if (crc != entry.crc) {
        std::error_code ignored;
        (void)std::filesystem::remove(target, ignored);
        fail(utils::exception::InternalCode::Codec, "zip: damaged entry " + entry.name);
    }
}
