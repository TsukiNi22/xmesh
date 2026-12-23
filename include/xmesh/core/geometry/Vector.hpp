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
##  @file Vector.hpp

File Description:
##  Points, 3x3 matrices and similarities (scale, rotation, translation) in double
\**************************************************************/

#ifndef XMESH_VECTOR_H
    #define XMESH_VECTOR_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _hot, _nodiscard
    #include <cstddef>          // std::size_t
    #include <array>            // std::array
    #include <cmath>            // std::sqrt

namespace xmesh::geometry { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    _nodiscard inline double length(void) const       {return std::sqrt(this->x * this->x + this->y * this->y + this->z * this->z);};
    _nodiscard inline double at(const int axis) const {return axis == 0 ? this->x : (axis == 1 ? this->y : this->z);};
    bool operator==(const xmesh::geometry::Vec3& other) const = default;
};

_hot _nodiscard inline xmesh::geometry::Vec3 operator+(const xmesh::geometry::Vec3& a, const xmesh::geometry::Vec3& b) {return {a.x + b.x, a.y + b.y, a.z + b.z};};
_hot _nodiscard inline xmesh::geometry::Vec3 operator-(const xmesh::geometry::Vec3& a, const xmesh::geometry::Vec3& b) {return {a.x - b.x, a.y - b.y, a.z - b.z};};
_hot _nodiscard inline xmesh::geometry::Vec3 operator*(const xmesh::geometry::Vec3& a, const double s)                 {return {a.x * s, a.y * s, a.z * s};};
_hot _nodiscard inline double dot(const xmesh::geometry::Vec3& a, const xmesh::geometry::Vec3& b)                      {return a.x * b.x + a.y * b.y + a.z * b.z;};
_hot _nodiscard inline xmesh::geometry::Vec3 cross(const xmesh::geometry::Vec3& a, const xmesh::geometry::Vec3& b)     {return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};};

// The zero vector stays zero
_hot _nodiscard inline xmesh::geometry::Vec3 normalized(const xmesh::geometry::Vec3& a)
{
    const double length = a.length();

    return length > 0.0 ? a * (1.0 / length) : a;
}

// Row major: m[row][column]
struct Mat3 {
    std::array<std::array<double, 3>, 3> m = {{{1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}}};

    _nodiscard inline xmesh::geometry::Vec3 row(const std::size_t i) const {return {this->m[i][0], this->m[i][1], this->m[i][2]};};
};

_hot _nodiscard inline xmesh::geometry::Vec3 operator*(const xmesh::geometry::Mat3& r, const xmesh::geometry::Vec3& v) {return {dot(r.row(0), v), dot(r.row(1), v), dot(r.row(2), v)};};

_nodiscard inline xmesh::geometry::Mat3 operator*(const xmesh::geometry::Mat3& a, const xmesh::geometry::Mat3& b)
{
    xmesh::geometry::Mat3 result;

    for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j)
            result.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j];
    }
    return result;
}

_nodiscard inline xmesh::geometry::Mat3 transposed(const xmesh::geometry::Mat3& a)
{
    xmesh::geometry::Mat3 result;

    for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j)
            result.m[i][j] = a.m[j][i];
    }
    return result;
}

// Unit quaternion (w, x, y, z), normalized here
_nodiscard inline xmesh::geometry::Mat3 from_quaternion(const double w, const double x, const double y, const double z)
{
    const double n = std::sqrt(w * w + x * x + y * y + z * z);
    const double a = n > 0.0 ? w / n : 1.0;
    const double b = n > 0.0 ? x / n : 0.0;
    const double c = n > 0.0 ? y / n : 0.0;
    const double d = n > 0.0 ? z / n : 0.0;
    xmesh::geometry::Mat3 r;

    r.m = {{{1 - 2 * (c * c + d * d), 2 * (b * c - a * d), 2 * (b * d + a * c)},
            {2 * (b * c + a * d), 1 - 2 * (b * b + d * d), 2 * (c * d - a * b)},
            {2 * (b * d - a * c), 2 * (c * d + a * b), 1 - 2 * (b * b + c * c)}}};
    return r;
}

// The unit quaternion (w, x, y, z) of a rotation
_nodiscard inline std::array<double, 4> to_quaternion(const xmesh::geometry::Mat3& r)
{
    const std::array<std::array<double, 3>, 3>& m = r.m;
    const double trace = m[0][0] + m[1][1] + m[2][2];

    if (trace > 0.0) {
        const double s = 2.0 * std::sqrt(trace + 1.0);

        return {s / 4.0, (m[2][1] - m[1][2]) / s, (m[0][2] - m[2][0]) / s, (m[1][0] - m[0][1]) / s};
    }
    // The largest diagonal term keeps the division away from 0
    if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) {
        const double s = 2.0 * std::sqrt(1.0 + m[0][0] - m[1][1] - m[2][2]);

        return {(m[2][1] - m[1][2]) / s, s / 4.0, (m[0][1] + m[1][0]) / s, (m[0][2] + m[2][0]) / s};
    }
    if (m[1][1] > m[2][2]) {
        const double s = 2.0 * std::sqrt(1.0 + m[1][1] - m[0][0] - m[2][2]);

        return {(m[0][2] - m[2][0]) / s, (m[0][1] + m[1][0]) / s, s / 4.0, (m[1][2] + m[2][1]) / s};
    }

    const double s = 2.0 * std::sqrt(1.0 + m[2][2] - m[0][0] - m[1][1]);

    return {(m[1][0] - m[0][1]) / s, (m[0][2] + m[2][0]) / s, (m[1][2] + m[2][1]) / s, s / 4.0};
}

// p -> scale * rotation * p + translation
struct Similarity {
    double scale = 1.0;
    xmesh::geometry::Mat3 rotation;
    xmesh::geometry::Vec3 translation;

    _hot _nodiscard inline xmesh::geometry::Vec3 apply(const xmesh::geometry::Vec3& p) const {return this->rotation * p * this->scale + this->translation;};
};

// The similarity doing `first` then `then`
_nodiscard inline xmesh::geometry::Similarity compose(const xmesh::geometry::Similarity& then, const xmesh::geometry::Similarity& first)
{
    return {then.scale * first.scale, then.rotation * first.rotation, then.apply(first.translation)};
}

// The similarity undoing `a`
_nodiscard inline xmesh::geometry::Similarity inverse(const xmesh::geometry::Similarity& a)
{
    const xmesh::geometry::Mat3 back = transposed(a.rotation);

    return {1.0 / a.scale, back, back * a.translation * (-1.0 / a.scale)};
}

// Rotation bringing the direction `from` onto `to`
_nodiscard inline xmesh::geometry::Mat3 rotation_between(const xmesh::geometry::Vec3& from, const xmesh::geometry::Vec3& to)
{
    const xmesh::geometry::Vec3 a = normalized(from);
    const xmesh::geometry::Vec3 b = normalized(to);
    const xmesh::geometry::Vec3 v = cross(a, b);
    const double c = dot(a, b);

    // Opposite directions: half a turn around any axis across them
    if (c < -0.999999) {
        const xmesh::geometry::Vec3 axis = normalized(cross(a, std::abs(a.x) < 0.9 ? xmesh::geometry::Vec3{1, 0, 0} : xmesh::geometry::Vec3{0, 1, 0}));

        return from_quaternion(0.0, axis.x, axis.y, axis.z);
    }
    return from_quaternion(1.0 + c, v.x, v.y, v.z);
}

} // namespace end

#endif /* XMESH_VECTOR_H */
