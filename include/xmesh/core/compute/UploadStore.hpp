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
##  Captures received piece by piece, resumed after a lost connection and checked when complete
\**************************************************************/

#ifndef XMESH_UPLOADSTORE_H
    #define XMESH_UPLOADSTORE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <string_view>     // std::string_view
    #include <filesystem>      // std::filesystem::path
    #include <optional>        // std::optional
    #include <cstdint>         // std::uint64_t
    #include <chrono>          // std::chrono::hours
    #include <string>          // std::string
    #include <mutex>           // std::mutex

namespace xmesh::compute { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Upload {
    std::string id; // hexadecimal, given by the node
    std::string owner; // device that sends it
    std::string name; // of the capture, safe as a file name
    std::uint64_t size = 0;
    std::uint64_t received = 0;
    std::string sha256; // hexadecimal, empty: only the size is checked
};

//----------------------------------------------------------------//
/* CLASS */
/*
 * <folder>/<id>.part (the bytes received) and <id>.json. No path of the sender is used. Every method
 * with an owner refuses the upload of another device as an unknown one. Thread safe
*/
class UploadStore {
    private:
        std::filesystem::path _folder;
        mutable std::mutex _lock;

        // ---------- Pre-Function -------- //
        _nodiscard std::optional<xmesh::compute::Upload> read_(const std::string& id) const;
        _nodiscard xmesh::compute::Upload owned_(std::string_view id, std::string_view owner) const; // throws InvalidArgument
        void erase_(const std::string& id) const;

        // ------------ Function ---------- //
        _nodiscard inline std::filesystem::path part_(const std::string& id) const {return this->_folder / (id + ".part");};
        _nodiscard inline std::filesystem::path info_(const std::string& id) const {return this->_folder / (id + ".json");};

    public:
        // ---------- Pre-Function -------- //
        // An unfinished one with the same owner, size and sha256 goes on. Throws InvalidArgument: size or sha256
        // refused, too many unfinished ones or not enough space
        _nodiscard xmesh::compute::Upload begin(std::string_view owner, std::string_view name, const std::uint64_t size,
            std::string_view sha256 = "");
        // Bytes received. Throws InvalidArgument: unknown upload, not the next offset or past the size
        std::uint64_t write(std::string_view id, std::string_view owner, const std::uint64_t offset, std::string_view data);
        // The capture moved to `target`. Throws InvalidArgument: incomplete. Throws Codec: wrong sha256, the upload is removed
        xmesh::compute::Upload finish(std::string_view id, std::string_view owner, const std::filesystem::path& target);
        _nodiscard std::optional<xmesh::compute::Upload> find(std::string_view id, std::string_view owner) const;
        void remove(std::string_view id, std::string_view owner);
        void prune(const std::chrono::hours age); // unfinished ones not written for this long

        // ---------- Constructor --------- //
        explicit UploadStore(std::filesystem::path folder); // created, private
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// A name of a sender made safe for a file or a project: [A-Za-z0-9._-], 48 characters, never empty
_nodiscard std::string safe_label(std::string_view name);

} // namespace end

#endif /* XMESH_UPLOADSTORE_H */
