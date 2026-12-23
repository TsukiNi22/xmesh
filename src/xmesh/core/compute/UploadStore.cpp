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
##  One part file and one JSON per upload, the size of the part is what was received
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/compute/UploadStore.hpp"
#include "xmesh/core/compute/protocol.hpp"
#include "x/security/crypto/random.hpp"
#include "x/app/settings/Document.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/security/crypto/hash.hpp"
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

    for (const char c: name.substr(0, LABEL)) {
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

_nodiscard std::optional<xmesh::compute::Upload> xmesh::compute::UploadStore::read_(const std::string& id) const
{
    // An id of a sender never reaches the disk unchecked
    if (id.empty() || id.size() > LABEL || !is_hex(id)) return std::nullopt;

    x::app::Document document(this->info_(id));
    xmesh::compute::Upload upload;
    std::error_code error;

    if (!document.load()) return std::nullopt;
    upload.id = id;
    upload.owner = document.get("owner", "");
    upload.name = document.get("name", "");
    upload.size = document.get<std::uint64_t>("size", 0);
    upload.sha256 = document.get("sha256", "");

    const std::uintmax_t received = std::filesystem::file_size(this->part_(id), error);

    upload.received = error ? 0 : received;
    return upload;
}

_nodiscard xmesh::compute::Upload xmesh::compute::UploadStore::owned_(std::string_view id, std::string_view owner) const
{
    const std::optional<xmesh::compute::Upload> upload = this->read_(std::string(id));

    if (!upload || upload->owner != owner) refuse("unknown upload");
    return *upload;
}

void xmesh::compute::UploadStore::erase_(const std::string& id) const
{
    std::error_code ignored;

    (void)std::filesystem::remove(this->part_(id), ignored);
    (void)std::filesystem::remove(this->info_(id), ignored);
}

_nodiscard xmesh::compute::Upload xmesh::compute::UploadStore::begin(std::string_view owner, std::string_view name,
    const std::uint64_t size, std::string_view sha256)
{
    const std::lock_guard lock(this->_lock);
    std::size_t unfinished = 0;

    if (size == 0 || size > xmesh::compute::MAX_CAPTURE) refuse("capture of 1 byte to 4 GiB expected");
    if (!sha256.empty() && (sha256.size() != 64 || !is_hex(sha256))) refuse("sha256: 64 hexadecimal characters expected");
    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(this->_folder)) {
        if (entry.path().extension() != ".json") continue;

        const std::optional<xmesh::compute::Upload> other = this->read_(entry.path().stem().string());

        if (!other || other->owner != owner) continue;
        if (!sha256.empty() && other->sha256 == sha256 && other->size == size) return *other;
        ++unfinished;
    }
    if (unfinished >= xmesh::compute::MAX_UNFINISHED) refuse("too many unfinished uploads");
    // The capture and what is unpacked from it
    if (std::filesystem::space(this->_folder).available / 2 < size) refuse("not enough space on the compute machine");

    const xmesh::compute::Upload upload{x::security::random_id(), std::string(owner), xmesh::compute::safe_label(name), size, 0,
        std::string(sha256)};
    x::app::Document document(this->info_(upload.id));

    document.set("owner", upload.owner);
    document.set("name", upload.name);
    document.set("size", upload.size);
    document.set("sha256", upload.sha256);
    document.save();
    x::app::write_file(this->part_(upload.id), "");
    return upload;
}

std::uint64_t xmesh::compute::UploadStore::write(std::string_view id, std::string_view owner, const std::uint64_t offset,
    std::string_view data)
{
    const std::lock_guard lock(this->_lock);
    const xmesh::compute::Upload upload = this->owned_(id, owner);

    if (offset != upload.received) refuse("expected offset " + std::to_string(upload.received));
    if (data.size() > upload.size - upload.received) refuse("more bytes than announced");

    std::ofstream file(this->part_(upload.id), std::ios::binary | std::ios::app);

    file.write(data.data(), static_cast<std::streamsize>(data.size()));
    file.close();
    if (!file) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "upload not written");
    return upload.received + data.size();
}

xmesh::compute::Upload xmesh::compute::UploadStore::finish(std::string_view id, std::string_view owner,
    const std::filesystem::path& target)
{
    const std::lock_guard lock(this->_lock);
    const xmesh::compute::Upload upload = this->owned_(id, owner);

    if (upload.received != upload.size) refuse("incomplete upload: " + std::to_string(upload.received) + " bytes received");
    if (!upload.sha256.empty()) {
        const std::string read = x::security::to_hex(x::security::sha256_file(this->part_(upload.id)));
        std::string expected = upload.sha256;

        for (char& c: expected)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (read != expected) {
            this->erase_(upload.id);
            throw utils::exception::ErrorException(utils::exception::InternalCode::Codec, "the capture was damaged on the way");
        }
    }
    std::filesystem::rename(this->part_(upload.id), target);
    this->erase_(upload.id);
    return upload;
}

_nodiscard std::optional<xmesh::compute::Upload> xmesh::compute::UploadStore::find(std::string_view id, std::string_view owner) const
{
    const std::lock_guard lock(this->_lock);
    std::optional<xmesh::compute::Upload> upload = this->read_(std::string(id));

    if (upload && upload->owner != owner) return std::nullopt;
    return upload;
}

void xmesh::compute::UploadStore::remove(std::string_view id, std::string_view owner)
{
    const std::lock_guard lock(this->_lock);

    this->erase_(this->owned_(id, owner).id);
}

void xmesh::compute::UploadStore::prune(const std::chrono::hours age)
{
    const std::lock_guard lock(this->_lock);
    const std::filesystem::file_time_type limit = std::filesystem::file_time_type::clock::now() - age;
    std::vector<std::string> old;

    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(this->_folder))
        if (entry.path().extension() == ".part" && entry.last_write_time() <= limit) old.push_back(entry.path().stem().string());
    for (const std::string& id: old)
        this->erase_(id);
}
