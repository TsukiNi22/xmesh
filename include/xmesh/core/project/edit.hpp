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
##  @file edit.hpp

File Description:
##  Cleanup and merge of the model of a project, kept beside the one of the engines
\**************************************************************/

#ifndef XMESH_EDIT_H
    #define XMESH_EDIT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "x/app/settings/access.hpp" // x::app::Value
    #include "../geometry/Vector.hpp"    // xmesh::geometry::Vec3
    #include "../mesh/topology.hpp"      // xmesh::mesh::Health, Bounds, Mesh
    #include "x/app/job/Job.hpp"         // x::app::Job, x::app::JobListener
    #include "Project.hpp"               // xmesh::project::Project
    #include <string_view>               // std::string_view
    #include <stop_token>                // std::stop_token
    #include <functional>                // std::function
    #include <optional>                  // std::optional
    #include <cstddef>                   // std::size_t
    #include <memory>                    // std::unique_ptr
    #include <string>                    // std::string
    #include <vector>                    // std::vector
    #include <span>                      // std::span

namespace xmesh::project { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using EditProgress = std::function<void(std::size_t done, std::size_t total, std::string_view step)>;

//----------------------------------------------------------------//
/* STRUCT */

// The steps asked, done in this order
struct CleanRequest {
    std::optional<xmesh::mesh::Bounds> crop; // in the unit of the shown model
    bool floor = false;
    bool pieces = false; // small loose ones
    bool holes = false;
    bool smooth = false;
    bool solid = false; // closed for printing, the texture is lost
    std::size_t faces = 0; // most triangles wanted, 0 = as it is

    _nodiscard inline bool empty(void) const {return !this->crop && !this->floor && !this->pieces && !this->holes && !this->smooth && !this->solid && this->faces == 0;};
};

struct CleanReport {
    std::size_t before = 0; // triangles, points for a cloud
    std::size_t after = 0;
    xmesh::mesh::Health health; // of the result
    std::vector<std::string> notes; // what each step did
};

// How one pass was moved onto the other
struct Fit {
    double rms = 0.0; // gap between the two passes, 0 = only the points given
    double overlap = 0.0;
};

struct MergeReport {
    double rms = 0.0; // gap between the two passes, 0 = only the points given
    double overlap = 0.0;
    std::size_t added = 0; // triangles, points for a cloud
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// The request of the web page: {"crop": {"low": [x, y, z], "high": [...]}, "floor": true, ..., "faces": 100000}.
// Throws InvalidArgument: unknown key or wrong type
_nodiscard xmesh::project::CleanRequest clean_request(const x::app::Value& value);
// Throws Read: not built. Throws InvalidArgument: nothing asked. Throws InvalidAction: the steps would leave nothing.
// A stop requested: nothing is saved
xmesh::project::CleanReport clean(const xmesh::project::Project& project, const xmesh::project::CleanRequest& request,
    const xmesh::project::EditProgress& progress = {}, const std::stop_token& stop = {});
// Moves `moving` onto `fixed`: the pairs of points, when given, are where the fit starts. Passes that both have a real
// scale are only moved, never resized. Throws InvalidArgument: less than 3 pairs, or the passes do not fit
xmesh::project::Fit align_pass(xmesh::mesh::Mesh& moving, const xmesh::mesh::Mesh& fixed,
    std::span<const xmesh::geometry::Vec3> points = {}, std::span<const xmesh::geometry::Vec3> onto = {});
// Adds to `project` what `other` saw and it did not. `points` of `other` are the same places as `onto` of `project`
// (3 or more, or none). Throws InvalidArgument: the passes do not fit. A stop requested: nothing is saved
xmesh::project::MergeReport merge(const xmesh::project::Project& project, const xmesh::project::Project& other,
    std::span<const xmesh::geometry::Vec3> points = {}, std::span<const xmesh::geometry::Vec3> onto = {}, const std::stop_token& stop = {});

// The same two as background jobs for the interfaces, nothing kept to resume them
_nodiscard std::unique_ptr<x::app::Job> make_clean_job(const std::filesystem::path& folder, const xmesh::project::CleanRequest& request,
    x::app::JobListener listener = {});
_nodiscard std::unique_ptr<x::app::Job> make_merge_job(const std::filesystem::path& folder, const std::filesystem::path& other,
    x::app::JobListener listener = {});

} // namespace end

#endif /* XMESH_EDIT_H */
