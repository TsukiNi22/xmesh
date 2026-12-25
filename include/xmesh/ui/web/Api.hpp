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
##  @file Api.hpp

File Description:
##  Requests of the web viewer: projects, model, scale, export and build
\**************************************************************/

#ifndef XMESH_API_H
    #define XMESH_API_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _nodiscard
    #include "../../core/project/Context.hpp"    // xmesh::project::Context
    #include "../../core/project/Project.hpp"    // xmesh::project::Project
    #include "x/net/http/Response.hpp"           // x::net::Response
    #include "x/net/http/Request.hpp"            // x::net::Request
    #include "x/app/job/Job.hpp"                 // x::app::Job
    #include <string_view>                       // std::string_view
    #include <memory>                            // std::unique_ptr
    #include <string>                            // std::string

namespace xmesh::ui { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * No socket and no session here: the server checks who asks, then calls handle().
 * One task at a time (build, splats, cleanup, merge, comparison, marker), its project cannot be rescaled meanwhile. Not thread safe
*/
class Api {
    private:
        const xmesh::project::Context& _context;
        std::string _building; // project of _job
        std::string _kind; // of _job: build, splats, clean, merge, compare, marker
        std::unique_ptr<x::app::Job> _job; // last: cancelled and joined first

        // ---------- Pre-Function -------- //
        _nodiscard xmesh::project::Project project_(const x::net::Request& request) const;
        _nodiscard bool busy_(std::string_view name) const; // "": any project
        _nodiscard x::net::Response list_(void) const;
        _nodiscard x::net::Response show_(const x::net::Request& request) const;
        _nodiscard x::net::Response model_(const x::net::Request& request) const;
        _nodiscard x::net::Response scale_(const x::net::Request& request);
        _nodiscard x::net::Response measure_(const x::net::Request& request) const; // of points (POST) or of the model
        _nodiscard x::net::Response export_(const x::net::Request& request) const;
        _nodiscard x::net::Response build_(const x::net::Request& request);
        _nodiscard x::net::Response splats_(const x::net::Request& request);
        _nodiscard x::net::Response clean_(const x::net::Request& request);
        _nodiscard x::net::Response merge_(const x::net::Request& request);
        _nodiscard x::net::Response compare_(const x::net::Request& request);
        _nodiscard x::net::Response comparison_(const x::net::Request& request) const; // figures of the last one
        _nodiscard x::net::Response plan_(const x::net::Request& request) const;
        _nodiscard x::net::Response revert_(const x::net::Request& request);
        _nodiscard x::net::Response state_(void) const;
        _nodiscard x::net::Response route_(const x::net::Request& request);

    public:
        // ---------- Pre-Function -------- //
        // Answers any request under "/api/": errors become {"error": text}
        _nodiscard x::net::Response handle(const x::net::Request& request);

        // ---------- Constructor --------- //
        explicit Api(const xmesh::project::Context& context);
};

} // namespace end

#endif /* XMESH_API_H */
