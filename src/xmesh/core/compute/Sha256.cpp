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
##  @file Sha256.cpp

File Description:
##  The EVP digest of OpenSSL
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/compute/Sha256.hpp"
#include "x/security/crypto/bytes.hpp"
#include <openssl/evp.h>

[[noreturn]] static void fail(void)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "sha256 not computed");
}

xmesh::compute::Sha256::Sha256(void)
: _context{EVP_MD_CTX_new(), EVP_MD_CTX_free}
{
    if (!this->_context || EVP_DigestInit_ex(this->_context.get(), EVP_sha256(), nullptr) != 1) fail();
}

void xmesh::compute::Sha256::update(std::string_view data) // xstyle: ignore CPP-SINGLE-STATEMENT (the header of OpenSSL stays out of the .hpp)
{
    if (EVP_DigestUpdate(this->_context.get(), data.data(), data.size()) != 1) fail();
}

_nodiscard std::string xmesh::compute::Sha256::hex(void) const
{
    const xmesh::compute::DigestContext copy{EVP_MD_CTX_new(), EVP_MD_CTX_free};
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int size = 0;

    // Finishing ends a context: the copy is finished
    if (!copy || EVP_MD_CTX_copy_ex(copy.get(), this->_context.get()) != 1) fail();
    if (EVP_DigestFinal_ex(copy.get(), digest, &size) != 1) fail();
    return x::security::to_hex({reinterpret_cast<const char*>(digest), size});
}
