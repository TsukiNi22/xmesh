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
##  @file summary.hpp

File Description:
##  State of a project as every interface shows it
\**************************************************************/

#ifndef XMESH_SUMMARY_H
    #define XMESH_SUMMARY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "x/app/settings/access.hpp" // x::app::Value
    #include "../geometry/Vector.hpp"    // xmesh::geometry::Vec3
    #include "../scale/scale.hpp"        // xmesh::scale::Estimate
    #include "Project.hpp"               // xmesh::project::Project
    #include <cstddef>                   // std::size_t
    #include <string>                    // std::string

namespace xmesh::project { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Summary {
    std::string name;
    std::string mode;
    std::size_t photos = 0;
    bool built = false;
    bool edited = false; // cleaned or merged since it was built
    bool splats = false; // gaussian splats were trained
    xmesh::scale::Estimate estimate;
    /* of the model, filled when asked and built */
    std::size_t vertices = 0;
    std::size_t triangles = 0;
    xmesh::geometry::Vec3 size; // metres when scaled, else units of the model

    _nodiscard inline bool scaled(void) const {return this->estimate.source != xmesh::scale::Source::None;};
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// `withModel` reads the model: slow on a big one
_nodiscard xmesh::project::Summary summarize(const xmesh::project::Project& project, const bool withModel);
_nodiscard x::app::Value summary_json(const xmesh::project::Summary& summary);
_nodiscard std::string summary_text(const xmesh::project::Summary& summary); // several lines, "key: value"
// "12.3 x 4.0 x 8.1 cm" (metres from 2 m), or "unscaled"
_nodiscard std::string size_text(const xmesh::project::Summary& summary);

} // namespace end

#endif /* XMESH_SUMMARY_H */
