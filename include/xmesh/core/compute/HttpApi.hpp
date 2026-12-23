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
##  @file HttpApi.hpp

File Description:
##  The same jobs over HTTP, for the phone: a session token in the Authorization header
\**************************************************************/

#ifndef XMESH_HTTPAPI_H
    #define XMESH_HTTPAPI_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>         // _nodiscard
    #include "Session.hpp"             // xmesh::compute::Services
    #include <x/net/http/Response.hpp> // x::net::Response
    #include <x/net/http/Request.hpp>  // x::net::Request
    #include <optional>                // std::optional
    #include <string>                  // std::string

namespace xmesh::compute { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * POST /api/upload {"name","size","sha256"}     -> {"id","offset","chunk"}
 * POST /api/upload/<id>?offset=N (the piece)    -> {"offset"}
 * POST /api/finish/<id>                         -> {"job"}
 * GET  /api/jobs, POST /api/cancel/<id>         -> {"jobs"}
 * GET  /api/result/<id>?offset=N                -> a piece of the GLB, its whole size in X-File-Size
 * GET  /api/log/<id>?offset=N                   -> the same for the build log
 * No cookie is read: another site of a browser cannot act with them. The node runs it on its worker; a piece
 * of a file is answered by its place, the server reads it while it sends
*/
class HttpApi {
    private:
        xmesh::compute::Services _services;

        // ---------- Pre-Function -------- //
        _nodiscard std::optional<std::string> device_(const x::net::Request& request) const; // nullopt: not authenticated
        _nodiscard x::net::Response route_(const x::net::Request& request, const std::string& device);

    public:
        // ---------- Pre-Function -------- //
        _nodiscard x::net::Response handle(const x::net::Request& request);

        // ---------- Constructor --------- //
        explicit HttpApi(xmesh::compute::Services services): _services{std::move(services)} { /* Nothing */ };
};

} // namespace end

#endif /* XMESH_HTTPAPI_H */
