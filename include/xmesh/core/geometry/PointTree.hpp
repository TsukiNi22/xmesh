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
##  @file PointTree.hpp

File Description:
##  Nearest point of a fixed set (k-d tree), for alignment, merge and comparison of meshes
\**************************************************************/

#ifndef XMESH_POINTTREE_H
    #define XMESH_POINTTREE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _hot, _nodiscard
    #include "Vector.hpp"       // xmesh::geometry::Vec3
    #include <optional>         // std::optional
    #include <cstddef>          // std::size_t
    #include <cstdint>          // std::uint32_t
    #include <limits>           // std::numeric_limits
    #include <vector>           // std::vector

namespace xmesh::geometry { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Nearest {
    std::size_t index = 0; // in the points given to the tree
    double distance = 0.0;
};

//----------------------------------------------------------------//
/* CLASS */

// The tree is implicit: each range of `_order` has its median at the middle, split on x, y, z in turn
class PointTree {
    private:
        std::vector<xmesh::geometry::Vec3> _points;
        std::vector<std::uint32_t> _order;

        // ---------- Pre-Function -------- //
        void build_(const std::size_t first, const std::size_t last, const int axis);
        _hot void search_(const xmesh::geometry::Vec3& p, const std::size_t first, const std::size_t last, const int axis,
            double& best, std::size_t& found) const;

    public:
        // ---------- Pre-Function -------- //
        // nullopt: no point closer than `radius`
        _hot _nodiscard std::optional<xmesh::geometry::Nearest> nearest(const xmesh::geometry::Vec3& p,
            const double radius = std::numeric_limits<double>::infinity()) const;

        // ------------ Function ---------- //
        _nodiscard inline std::size_t size(void) const                                  {return this->_points.size();};
        _nodiscard inline const xmesh::geometry::Vec3& point(const std::size_t i) const {return this->_points[i];};

        // ---------- Constructor --------- //
        explicit PointTree(std::vector<xmesh::geometry::Vec3> points);
};

} // namespace end

#endif /* XMESH_POINTTREE_H */
