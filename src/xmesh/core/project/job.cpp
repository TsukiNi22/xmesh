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
##  @file job.cpp

File Description:
##  A task of the app whose failure says why
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/project/job.hpp"
#include <stdexcept>
#include <utility>

_nodiscard std::unique_ptr<x::app::Job> xmesh::project::make_job(std::string name, x::app::JobWork work,
    std::filesystem::path checkpoint, x::app::JobListener listener)
{
    x::app::JobWork told = [work = std::move(work)](x::app::JobControl& control) {
        try {
            work(control);
        } catch (const utils::exception::IException& e) {
            throw std::runtime_error(e.info()); // xstyle: ignore LU-EXCEPTION (x::app::Job reports what())
        }
    };

    return std::make_unique<x::app::Job>(std::move(name), std::move(told), std::move(checkpoint), std::move(listener));
}
