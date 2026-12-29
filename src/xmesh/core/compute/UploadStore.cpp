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
##  @file UploadStore.cpp

File Description:
##  One part file per upload, its digest advanced with each piece
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/compute/UploadStore.hpp"
#include "xmesh/core/compute/protocol.hpp"
#include "x/security/crypto/random.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/app/paths/files.hpp"
#include <algorithm>
#include <fstream>
#include <utility>
#include <vector>
#include <cctype>

static constexpr std::size_t LABEL = 48;

[[noreturn]] static void refuse(const std::string& reason)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, reason);
}

static bool is_hex(std::string_view text)
{
    return std::all_of(text.begin(), text.end(), [](const char c) {return std::isxdigit(static_cast<unsigned char>(c)) != 0;});
}

_nodiscard std::string xmesh::compute::safe_label(std::string_view name)
{
    std::string label;

    for (const char c: name) {
        if (label.size() >= LABEL) break;
        // One '-' for a whole UTF-8 character
        if ((static_cast<unsigned char>(c) & 0xC0) == 0x80) continue;

        const bool kept = std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-' || c == '.';

        label += kept ? c : '-';
    }
    label.erase(0, label.find_first_not_of("-."));
    return label.empty() ? "scan" : label;
}

xmesh::compute::UploadStore::UploadStore(std::filesystem::path folder)
: _folder{std::move(folder)}
{
    x::app::make_private_folder(this->_folder);
}

_nodiscard xmesh::compute::UploadStore::Entry& xmesh::compute::UploadStore::owned_(std::string_view id, std::string_view owner)
{
    // An id of a sender is only looked up: no path is made from an unknown one
    const auto it = this->_entries.find(id);

    if (it == this->_entries.end() || it->second.upload.owner != owner) refuse("unknown upload");
    return it->second;
}

void xmesh::compute::UploadStore::erase_(const std::string id)
{
    std::error_code ignored;

    (void)std::filesystem::remove(this->part_(id), ignored);
    (void)this->_entries.erase(id);
}

_nodiscard xmesh::compute::Upload xmesh::compute::UploadStore::begin(std::string_view owner, std::string_view name,
    const std::uint64_t size, std::string_view sha256)
{
    const std::lock_guard lock(this->_lock);
    std::string expected(sha256);
    std::size_t unfinished = 0;

    if (size == 0 || size > xmesh::compute::MAX_CAPTURE) refuse("capture of 1 byte to 4 GiB expected");
    if (!sha256.empty() && (sha256.size() != 64 || !is_hex(sha256))) refuse("sha256: 64 hexadecimal characters expected");
    for (char& c: expected)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    for (auto &[id, entry]: this->_entries) {
        if (entry.upload.owner != owner) continue;
        if (!expected.empty() && entry.upload.sha256 == expected && entry.upload.size == size) {
            entry.upload.claim = ++this->_claims;
            entry.touched = std::chrono::steady_clock::now();
            return entry.upload;
        }
        ++unfinished;
    }
    if (unfinished >= xmesh::compute::MAX_UNFINISHED) refuse("too many unfinished uploads");
    // The capture and what is unpacked from it
    if (std::filesystem::space(this->_folder).available / 2 < size) refuse("not enough space on the compute machine");

    const xmesh::compute::Upload upload{x::security::random_id(), std::string(owner), xmesh::compute::safe_label(name), size, 0,
        expected, ++this->_claims};

    x::app::write_file(this->part_(upload.id), "");
    (void)this->_entries.emplace(upload.id, Entry{upload, {}, std::chrono::steady_clock::now()});
    return upload;
}

std::uint64_t xmesh::compute::UploadStore::write(std::string_view id, std::string_view owner, const std::uint64_t offset,
    std::string_view data)
{
    const std::lock_guard lock(this->_lock);
    Entry& entry = this->owned_(id, owner);

    if (offset != entry.upload.received) refuse("expected offset " + std::to_string(entry.upload.received));
    if (data.size() > entry.upload.size - entry.upload.received) {
        this->erase_(entry.upload.id);
        refuse("more bytes than announced");
    }
    try {
        std::ofstream file(this->part_(entry.upload.id), std::ios::binary | std::ios::app);

        file.write(data.data(), static_cast<std::streamsize>(data.size()));
        file.close();
        if (!file) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "upload not written");
        entry.digest.update(data);
    } catch (const utils::exception::IException&) {
        // The part and the digest do not match anymore
        this->erase_(entry.upload.id);
        throw;
    }
    entry.upload.received += data.size();
    entry.touched = std::chrono::steady_clock::now();
    return entry.upload.received;
}

xmesh::compute::Upload xmesh::compute::UploadStore::finish(std::string_view id, std::string_view owner,
    const std::filesystem::path& target)
{
    const std::lock_guard lock(this->_lock);
    const Entry& entry = this->owned_(id, owner);
    const xmesh::compute::Upload upload = entry.upload;
    std::error_code error;

    if (upload.received != upload.size) refuse("incomplete upload: " + std::to_string(upload.received) + " bytes received");
    if (!upload.sha256.empty() && x::security::to_hex(entry.digest.digest()) != upload.sha256) {
        this->erase_(upload.id);
        throw utils::exception::ErrorException(utils::exception::InternalCode::Codec, "the capture was damaged on the way");
    }

    const bool whole = std::filesystem::file_size(this->part_(upload.id), error) == upload.size && !error;

    if (whole) std::filesystem::rename(this->part_(upload.id), target, error);
    if (!whole || error) {
        this->erase_(upload.id);
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "upload not written");
    }
    (void)this->_entries.erase(upload.id);
    return upload;
}

_nodiscard std::optional<xmesh::compute::Upload> xmesh::compute::UploadStore::find(std::string_view id, std::string_view owner) const
{
    const std::lock_guard lock(this->_lock);
    const auto it = this->_entries.find(id);

    if (it == this->_entries.end() || it->second.upload.owner != owner) return std::nullopt;
    return it->second.upload;
}

void xmesh::compute::UploadStore::abandon(std::string_view id, const std::uint64_t claim)
{
    const std::lock_guard lock(this->_lock);
    const auto it = this->_entries.find(id);

    // Taken again by a newer connection of its device: it goes on there
    if (it != this->_entries.end() && it->second.upload.claim == claim) this->erase_(it->first);
}

void xmesh::compute::UploadStore::prune(const std::chrono::seconds age)
{
    const std::lock_guard lock(this->_lock);
    const std::chrono::steady_clock::time_point limit = std::chrono::steady_clock::now() - age;
    std::vector<std::string> old;

    for (const auto &[id, entry]: this->_entries)
        if (entry.touched <= limit) old.push_back(id);
    for (const std::string& id: old)
        this->erase_(id);
}

void xmesh::compute::UploadStore::clear(void)
{
    const std::lock_guard lock(this->_lock);
    std::vector<std::filesystem::path> parts;
    std::error_code ignored;

    this->_entries.clear();
    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(this->_folder))
        if (entry.path().extension() == ".part") parts.push_back(entry.path());
    for (const std::filesystem::path& part: parts)
        (void)std::filesystem::remove(part, ignored);
}
