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
##  @file Orbit.hpp

File Description:
##  Camera turning around a point, without any toolkit: the Qt view draws with it
\**************************************************************/

#ifndef XMESH_ORBIT_H
    #define XMESH_ORBIT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _cold, _hot, _nodiscard
    #include "../../core/geometry/Vector.hpp"    // xmesh::geometry::Vec3
    #include "../../core/mesh/Mesh.hpp"          // xmesh::mesh::Bounds
    #include <algorithm>                         // std::clamp
    #include <optional>                          // std::optional
    #include <utility>                           // std::pair
    #include <array>                             // std::array

namespace xmesh::ui { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Matrix = std::array<float, 16>; // column major, as OpenGL
using Pixel = std::pair<double, double>; // <x, y> from the top left

//----------------------------------------------------------------//
/* CLASS */
class Orbit {
    private:
        xmesh::geometry::Vec3 _target;
        double _yaw = 0.6;
        double _pitch = 0.4;
        double _distance = 1.0;
        double _radius = 1.0; // of what is shown

        // ---------- Pre-Function -------- //
        /* axes of the camera: <right, up, back> */
        _nodiscard std::array<xmesh::geometry::Vec3, 3> axes_(void) const;

    public:
        // ---------- Pre-Function -------- //
        /* moves, in pixels of the view */
        void turn(const double dx, const double dy);
        void pan(const double dx, const double dy, const double height);
        void fit(const xmesh::mesh::Bounds& bounds);

        /* view */
        _nodiscard xmesh::ui::Matrix camera(void) const; // world to eye
        _nodiscard xmesh::ui::Matrix projection(const double width, const double height) const;
        // Unit direction from the eye through a pixel
        _nodiscard xmesh::geometry::Vec3 ray(const xmesh::ui::Pixel& pixel, const double width, const double height) const;
        // nullopt: behind the eye
        _nodiscard std::optional<xmesh::ui::Pixel> project(const xmesh::geometry::Vec3& point, const double width, const double height) const;

        // ------------ Function ---------- //
        inline void zoom(const double factor)                        {this->_distance = std::clamp(this->_distance * factor, this->_radius / 100, this->_radius * 20);};
        _hot _nodiscard inline xmesh::geometry::Vec3 eye(void) const {return this->_target + this->axes_()[2] * this->_distance;};
};

} // namespace end

#endif /* XMESH_ORBIT_H */
