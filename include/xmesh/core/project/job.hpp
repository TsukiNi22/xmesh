/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author TsukiNi

File Name:
##  @file job.hpp

File Description:
##  A task of the app whose failure says why
\**************************************************************/

#ifndef XMESH_PROJECT_JOB_H
    #define XMESH_PROJECT_JOB_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>   // _nodiscard
    #include "x/app/job/Job.hpp" // x::app::Job, x::app::JobWork, x::app::JobListener
    #include <filesystem>        // std::filesystem::path
    #include <memory>            // std::unique_ptr
    #include <string>            // std::string

namespace xmesh::project { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// x::app::Job reports what(), which for a libutils error is only the family of the code: the info is reported instead
_nodiscard std::unique_ptr<x::app::Job> make_job(std::string name, x::app::JobWork work,
    std::filesystem::path checkpoint = {}, x::app::JobListener listener = {});

} // namespace end

#endif /* XMESH_PROJECT_JOB_H */
