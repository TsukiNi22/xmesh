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
##  @file UploadStore.hpp

File Description:
##  Captures received piece by piece, hashed while they arrive and checked when complete
\**************************************************************/

#ifndef XMESH_UPLOADSTORE_H
    #define XMESH_UPLOADSTORE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>            // _nodiscard
    #include <x/security/crypto/hash.hpp> // x::security::Sha256
    #include <string_view>                // std::string_view
    #include <filesystem>                 // std::filesystem::path
    #include <optional>                   // std::optional
    #include <cstdint>                    // std::uint64_t
    #include <chrono>                     // std::chrono::seconds, std::chrono::steady_clock
    #include <string>                     // std::string
    #include <mutex>                      // std::mutex
    #include <map>                        // std::map

namespace xmesh::compute { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Upload {
    std::string id; // hexadecimal, given by the node
    std::string owner; // device that sends it
    std::string name; // of the capture, safe as a file name
    std::uint64_t size = 0;
    std::uint64_t received = 0;
    std::string sha256; // hexadecimal, lower case, empty: only the size is checked
    std::uint64_t claim = 0; // of the last begin(): only that one may abandon it
};

//----------------------------------------------------------------//
/* CLASS */
/*
 * <folder>/<id>.part (the bytes received), the rest in memory: an upload does not outlive the node. No path
 * of the sender is used. Every method with an owner refuses the upload of another device as an unknown one.
 * One call writes at most one message of a client, nothing reads a part back. Thread safe
*/
class UploadStore {
    private:
        struct Entry {
            xmesh::compute::Upload upload;
            x::security::Sha256 digest; // of the bytes received
            std::chrono::steady_clock::time_point touched; // last begin() or write()
        };

        std::filesystem::path _folder;
        std::map<std::string, Entry, std::less<>> _entries; // by id
        std::uint64_t _claims = 0;
        mutable std::mutex _lock;

        // ---------- Pre-Function -------- //
        _nodiscard Entry& owned_(std::string_view id, std::string_view owner); // throws InvalidArgument
        void erase_(const std::string id); // its entry and its part. A copy: the id may be the one of the entry

        // ------------ Function ---------- //
        _nodiscard inline std::filesystem::path part_(const std::string& id) const {return this->_folder / (id + ".part");};

    public:
        // ---------- Pre-Function -------- //
        // An unfinished one with the same owner, size and sha256 goes on. Throws InvalidArgument: size or sha256
        // refused, too many unfinished ones or not enough space
        _nodiscard xmesh::compute::Upload begin(std::string_view owner, std::string_view name, const std::uint64_t size,
            std::string_view sha256 = "");
        // Bytes received. Throws InvalidArgument: unknown upload, not the next offset, past the size (removed).
        // Throws Write: not written, removed
        std::uint64_t write(std::string_view id, std::string_view owner, const std::uint64_t offset, std::string_view data);
        // The capture moved to `target`, nothing is read back. Throws InvalidArgument: incomplete. Throws Codec: wrong
        // sha256, removed. Throws Write: not moved, removed
        xmesh::compute::Upload finish(std::string_view id, std::string_view owner, const std::filesystem::path& target);
        _nodiscard std::optional<xmesh::compute::Upload> find(std::string_view id, std::string_view owner) const;
        // Removed when still held by this claim: its client is gone or failed. Nothing else is touched
        void abandon(std::string_view id, const std::uint64_t claim);
        void prune(const std::chrono::seconds age); // unfinished ones not written for this long
        void clear(void); // every unfinished one, and the parts left by a node that was killed

        // ---------- Constructor --------- //
        explicit UploadStore(std::filesystem::path folder); // created, private
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// A name of a sender made safe for a file or a project: [A-Za-z0-9._-], 48 characters, never empty
_nodiscard std::string safe_label(std::string_view name);

} // namespace end

#endif /* XMESH_UPLOADSTORE_H */
