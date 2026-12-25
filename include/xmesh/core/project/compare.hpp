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
##  @file compare.hpp

File Description:
##  Comparison of two scans of the same place: alignment, figures both ways and coloured copies kept in the project
\**************************************************************/

#ifndef XMESH_PROJECT_COMPARE_H
    #define XMESH_PROJECT_COMPARE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "x/app/settings/access.hpp" // x::app::Value
    #include "../geometry/Vector.hpp"    // xmesh::geometry::Vec3
    #include "../mesh/measure.hpp"       // xmesh::mesh::Line
    #include "../mesh/compare.hpp"       // xmesh::mesh::Deviation
    #include "x/app/job/Job.hpp"         // x::app::Job, x::app::JobListener
    #include "Project.hpp"               // xmesh::project::Project
    #include <filesystem>                // std::filesystem::path
    #include <stop_token>                // std::stop_token
    #include <optional>                  // std::optional
    #include <memory>                    // std::unique_ptr
    #include <string>                    // std::string
    #include <vector>                    // std::vector
    #include <span>                      // std::span

namespace xmesh::project { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Comparison {
    std::string other; // name of the second scan
    double rms = 0.0; // gap left by the alignment
    double overlap = 0.0;
    double tolerance = 0.0;
    bool scaled = false; // lengths are metres
    // Both scans scaled: size of the second over the first, minus 1 (0.01 = 1 % larger). Neither is resized
    std::optional<double> sizeDifference;
    xmesh::mesh::Deviation changed; // of the second scan from the first: what appeared or moved
    xmesh::mesh::Deviation missing; // of the first scan from the second: what is gone or was not seen
    std::filesystem::path changedFile; // the second scan coloured, placed on the first
    std::filesystem::path missingFile; // the first scan coloured
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// "sizes differ by 1.2 %", with what to do when over the limit
_nodiscard std::string size_difference_text(const double difference);

// The two coloured .ply and their figures (.json) go to the compare/ folder of `project`, no model is changed.
// `tolerance`: default 0.5 % of the diagonal. `points` and `onto` as for a merge.
// Throws Read: not built. Throws InvalidArgument: the passes do not fit, or a tolerance not above 0
xmesh::project::Comparison compare(const xmesh::project::Project& project, const xmesh::project::Project& other,
    const std::optional<double>& tolerance = std::nullopt, std::span<const xmesh::geometry::Vec3> points = {},
    std::span<const xmesh::geometry::Vec3> onto = {}, const std::stop_token& stop = {});
_nodiscard std::vector<xmesh::mesh::Line> comparison_lines(const xmesh::project::Comparison& comparison);
_nodiscard x::app::Value comparison_json(const xmesh::project::Comparison& comparison);
// `result`: filled by the task, to be read once it is done
_nodiscard std::unique_ptr<x::app::Job> make_compare_job(const std::filesystem::path& folder, const std::filesystem::path& other,
    const std::optional<double>& tolerance = std::nullopt, x::app::JobListener listener = {},
    std::shared_ptr<xmesh::project::Comparison> result = {});

} // namespace end

#endif /* XMESH_PROJECT_COMPARE_H */
