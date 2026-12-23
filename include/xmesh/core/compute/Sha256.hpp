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
##  @file Sha256.hpp

File Description:
##  Sha256 fed piece by piece
\**************************************************************/

#ifndef XMESH_SHA256_H
    #define XMESH_SHA256_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp> // _nodiscard
    #include <string_view>     // std::string_view
    #include <memory>          // std::unique_ptr
    #include <string>          // std::string

//----------------------------------------------------------------//
/* STRUCT */
struct evp_md_ctx_st; // EVP_MD_CTX of OpenSSL, its header stays in the .cpp

namespace xmesh::compute { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using DigestContext = std::unique_ptr<evp_md_ctx_st, void (*)(evp_md_ctx_st*)>; // freed by the function of OpenSSL

//----------------------------------------------------------------//
/* CLASS */

// x::security hashes a whole buffer or file only: a capture is hashed while it arrives. Movable
class Sha256 {
    private:
        DigestContext _context;

    public:
        // ---------- Pre-Function -------- //
        void update(std::string_view data); // throws Encryption
        _nodiscard std::string hex(void) const; // of what was fed so far, lower case. Throws Encryption

        // ---------- Constructor --------- //
        Sha256(void); // throws Encryption
};

} // namespace end

#endif /* XMESH_SHA256_H */
