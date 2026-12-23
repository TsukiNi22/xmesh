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
##  @file sparse.cpp

File Description:
##  Read the text model and intersect rays
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/recon/sparse.hpp"
#include <sstream>
#include <fstream>
#include <cmath>
#include <map>

namespace {

struct Camera {
    double fx = 0;
    double fy = 0;
    double cx = 0;
    double cy = 0;
};

[[noreturn]] void malformed(const std::string& why) // xstyle: ignore CPP-SINGLE-STATEMENT (helper of this file)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::Codec, "COLMAP model: " + why);
}

std::ifstream open(const std::filesystem::path& file)
{
    std::ifstream stream(file);

    if (!stream) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "can't read " + file.string());
    return stream;
}

std::map<std::uint32_t, Camera> read_cameras(const std::filesystem::path& file)
{
    std::ifstream stream = open(file);
    std::map<std::uint32_t, Camera> cameras;
    std::string line;

    while (std::getline(stream, line)) {
        if (line.empty() || line.front() == '#') continue;

        std::istringstream words(line);
        std::uint32_t id = 0;
        std::string model;
        double width = 0;
        double height = 0;
        Camera camera;

        if (!(words >> id >> model >> width >> height)) malformed("camera line");
        if (model == "PINHOLE") {
            if (!(words >> camera.fx >> camera.fy >> camera.cx >> camera.cy)) malformed("PINHOLE camera");
        } else if (model == "SIMPLE_PINHOLE") {
            if (!(words >> camera.fx >> camera.cx >> camera.cy)) malformed("SIMPLE_PINHOLE camera");
            camera.fy = camera.fx;
        } else {
            malformed("camera with distortion (" + model + "), expected the undistorted model");
        }
        if (camera.fx <= 0 || camera.fy <= 0) malformed("focal length");
        cameras[id] = camera;
    }
    return cameras;
}

// The determinant of the 3x3 system
double determinant(const xmesh::geometry::Mat3& a) // xstyle: ignore CPP-SINGLE-STATEMENT (helper of this file)
{
    return dot(a.row(0), cross(a.row(1), a.row(2)));
}

} // namespace

_nodiscard xmesh::geometry::Vec3 xmesh::recon::View::ray(const double x, const double y) const
{
    const xmesh::geometry::Vec3 local = {(x - this->cx) / this->fx, (y - this->cy) / this->fy, 1.0};

    return normalized(transposed(this->rotation) * local);
}

_nodiscard std::vector<xmesh::recon::View> xmesh::recon::read_views(const std::filesystem::path& folder)
{
    const std::map<std::uint32_t, Camera> cameras = read_cameras(folder / "cameras.txt");
    std::ifstream stream = open(folder / "images.txt");
    std::vector<xmesh::recon::View> views;
    std::string line;

    while (std::getline(stream, line)) {
        if (line.empty() || line.front() == '#') continue;

        std::istringstream words(line);
        std::uint32_t id = 0;
        std::uint32_t camera = 0;
        double q[4] = {};
        xmesh::recon::View view;

        if (!(words >> id >> q[0] >> q[1] >> q[2] >> q[3] >> view.translation.x >> view.translation.y >> view.translation.z >> camera >> view.name))
            malformed("image line");
        if (!cameras.contains(camera)) malformed("unknown camera");
        view.rotation = xmesh::geometry::from_quaternion(q[0], q[1], q[2], q[3]);
        view.fx = cameras.at(camera).fx;
        view.fy = cameras.at(camera).fy;
        view.cx = cameras.at(camera).cx;
        view.cy = cameras.at(camera).cy;
        views.push_back(std::move(view));
        (void)std::getline(stream, line); // the points seen by the image, not used
    }
    return views;
}

_nodiscard std::optional<xmesh::geometry::Vec3> xmesh::recon::triangulate(std::span<const xmesh::recon::Sight> sights)
{
    // Least squares on the distances to the rays: sum(I - d d') x = sum(I - d d') o
    xmesh::geometry::Mat3 a = {};
    xmesh::geometry::Vec3 b;

    if (sights.size() < 2) return std::nullopt;
    for (const xmesh::recon::Sight& sight: sights) {
        const xmesh::geometry::Vec3 d = sight.view->ray(sight.pixel[0], sight.pixel[1]);
        const xmesh::geometry::Vec3 o = sight.view->centre();
        double values[3] = {};

        for (std::size_t i = 0; i < 3; ++i) {
            for (std::size_t j = 0; j < 3; ++j) {
                const double p = (i == j ? 1.0 : 0.0) - d.at(i) * d.at(j);

                a.m[i][j] += p;
                values[i] += p * o.at(j);
            }
        }
        b = b + xmesh::geometry::Vec3{values[0], values[1], values[2]};
    }

    const double whole = determinant(a);
    if (std::abs(whole) < 1e-9) return std::nullopt;

    double solution[3] = {};

    for (std::size_t column = 0; column < 3; ++column) {
        xmesh::geometry::Mat3 replaced = a;

        for (std::size_t i = 0; i < 3; ++i)
            replaced.m[i][column] = b.at(i);
        solution[column] = determinant(replaced) / whole;
    }
    return xmesh::geometry::Vec3{solution[0], solution[1], solution[2]};
}
