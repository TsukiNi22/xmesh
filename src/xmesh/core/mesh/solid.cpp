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
##  @file solid.cpp

File Description:
##  Cells near the surface, flood from outside, then the border of what was not reached (marching tetrahedra)
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xmesh/core/geometry/PointTree.hpp"
#include "xmesh/core/geometry/triangle.hpp"
#include "xmesh/core/mesh/cleanup.hpp"
#include "xmesh/core/mesh/solid.hpp"
#include <unordered_map>
#include <algorithm>
#include <array>
#include <cmath>

// A cell is part of the wall when the surface passes this close to its centre, in cells
static constexpr double REACH = 0.87;
static constexpr double FAR = 1e12;
// The six tetrahedra of a cube around its diagonal (corners: x = 1, y = 2, z = 4): neighbours cubes agree
static constexpr std::array<std::array<std::size_t, 4>, 6> TETRAHEDRA = {{
    {0, 1, 3, 7}, {0, 1, 5, 7}, {0, 2, 3, 7}, {0, 2, 6, 7}, {0, 4, 5, 7}, {0, 4, 6, 7},
}};

struct Grid {
    xmesh::geometry::Vec3 origin;
    double cell = 1.0;
    std::array<std::size_t, 3> size = {0, 0, 0};

    std::size_t count(void) const                                                                    {return this->size[0] * this->size[1] * this->size[2];};
    std::size_t index(const std::size_t x, const std::size_t y, const std::size_t z) const           {return x + this->size[0] * (y + this->size[1] * z);};
    xmesh::geometry::Vec3 point(const std::size_t x, const std::size_t y, const std::size_t z) const {return this->origin + xmesh::geometry::Vec3{static_cast<double>(x), static_cast<double>(y), static_cast<double>(z)} * this->cell;};
};

// Cells within REACH of a triangle, or of a point for a cloud
static std::vector<bool> walls(const xmesh::mesh::Mesh& mesh, const Grid& grid)
{
    std::vector<bool> wall(grid.count(), false);
    const double reach = grid.cell * REACH;
    const std::size_t shapes = mesh.triangles.empty() ? mesh.positions.size() : mesh.triangles.size();

    for (std::size_t i = 0; i < shapes; ++i) {
        const xmesh::mesh::Triangle t = mesh.triangles.empty()
            ? xmesh::mesh::Triangle{static_cast<std::uint32_t>(i), static_cast<std::uint32_t>(i), static_cast<std::uint32_t>(i)} : mesh.triangles[i];
        const xmesh::geometry::Vec3& a = mesh.positions[t[0]];
        const xmesh::geometry::Vec3& b = mesh.positions[t[1]];
        const xmesh::geometry::Vec3& c = mesh.positions[t[2]];
        std::array<std::size_t, 3> first{};
        std::array<std::size_t, 3> last{};

        for (int axis = 0; axis < 3; ++axis) {
            const double low = std::min({a.at(axis), b.at(axis), c.at(axis)}) - reach - grid.origin.at(axis);
            const double high = std::max({a.at(axis), b.at(axis), c.at(axis)}) + reach - grid.origin.at(axis);

            first[static_cast<std::size_t>(axis)] = static_cast<std::size_t>(std::max(0.0, std::ceil(low / grid.cell)));
            last[static_cast<std::size_t>(axis)] = std::min(grid.size[static_cast<std::size_t>(axis)] - 1,
                static_cast<std::size_t>(std::max(0.0, std::floor(high / grid.cell))));
        }
        for (std::size_t z = first[2]; z <= last[2]; ++z) {
            for (std::size_t y = first[1]; y <= last[1]; ++y) {
                for (std::size_t x = first[0]; x <= last[0]; ++x) {
                    const xmesh::geometry::Vec3 p = grid.point(x, y, z);

                    if ((p - closest_on_triangle(p, a, b, c)).length() <= reach) wall[grid.index(x, y, z)] = true;
                }
            }
        }
    }
    return wall;
}

// Where the parabolas of the points q and p of a line meet
static double crossing_at(const std::vector<double>& f, const std::size_t q, const std::size_t p)
{
    return ((f[q] + static_cast<double>(q * q)) - (f[p] + static_cast<double>(p * p))) / (2.0 * (static_cast<double>(q) - static_cast<double>(p)));
}

// Squared distance in cells to the nearest source, one axis after the other (Felzenszwalb and Huttenlocher)
static std::vector<float> distances(const std::vector<bool>& sources, const Grid& grid)
{
    std::vector<float> result(grid.count());
    const std::array<std::size_t, 3> step = {1, grid.size[0], grid.size[0] * grid.size[1]};

    for (std::size_t i = 0; i < result.size(); ++i)
        result[i] = sources[i] ? 0.0f : static_cast<float>(FAR);
    for (std::size_t axis = 0; axis < 3; ++axis) {
        const std::size_t n = grid.size[axis];
        const std::size_t u = (axis + 1) % 3;
        const std::size_t v = (axis + 2) % 3;
        std::vector<double> f(n);
        std::vector<std::size_t> apex(n); // parabolas of the lower envelope
        std::vector<double> from(n + 1); // where each one starts to be the lowest

        for (std::size_t a = 0; a < grid.size[u]; ++a) {
            for (std::size_t b = 0; b < grid.size[v]; ++b) {
                const std::size_t base = a * step[u] + b * step[v];
                std::size_t k = 0;

                for (std::size_t q = 0; q < n; ++q)
                    f[q] = result[base + q * step[axis]];
                apex[0] = 0;
                from[0] = -FAR * 2;
                from[1] = FAR * 2;
                for (std::size_t q = 1; q < n; ++q) {
                    double s = crossing_at(f, q, apex[k]);

                    while (k > 0 && s <= from[k]) s = crossing_at(f, q, apex[--k]);
                    ++k;
                    apex[k] = q;
                    from[k] = s;
                    from[k + 1] = FAR * 2;
                }
                k = 0;
                for (std::size_t q = 0; q < n; ++q) {
                    while (from[k + 1] < static_cast<double>(q)) ++k;

                    const double away = static_cast<double>(q) - static_cast<double>(apex[k]);

                    result[base + q * step[axis]] = static_cast<float>(away * away + f[apex[k]]);
                }
            }
        }
    }
    return result;
}

// Cells reached from the border of the grid without crossing a blocked one
static std::vector<bool> flood(const std::vector<float>& walled, const double radius, const Grid& grid)
{
    const std::array<std::size_t, 3>& size = grid.size;
    std::vector<bool> outside(grid.count(), false);
    std::vector<std::size_t> todo = {0}; // the margin around the mesh joins every face of the grid

    outside[0] = true;
    while (!todo.empty()) {
        const std::size_t at = todo.back();
        const std::array<std::size_t, 3> place = {at % size[0], at / size[0] % size[1], at / (size[0] * size[1])};
        const std::array<std::size_t, 3> step = {1, size[0], size[0] * size[1]};
        const auto visit = [&outside, &todo, &walled, radius](const std::size_t next) { // xstyle: ignore CPP-AUTO (closure over locals: its type cannot be written)
            if (outside[next] || walled[next] <= radius * radius) return;
            outside[next] = true;
            todo.push_back(next);
        };

        todo.pop_back();
        for (std::size_t axis = 0; axis < 3; ++axis) {
            if (place[axis] > 0) visit(at - step[axis]);
            if (place[axis] + 1 < size[axis]) visit(at + step[axis]);
        }
    }
    return outside;
}

// Surface where the field (positive inside) changes sign, one point per crossed edge of the grid
static xmesh::mesh::Mesh contour(const std::vector<float>& field, const Grid& grid)
{
    xmesh::mesh::Mesh mesh;
    std::unordered_map<std::uint64_t, std::uint32_t> points;

    for (std::size_t z = 0; z + 1 < grid.size[2]; ++z) {
        for (std::size_t y = 0; y + 1 < grid.size[1]; ++y) {
            for (std::size_t x = 0; x + 1 < grid.size[0]; ++x) {
                std::array<std::size_t, 8> at{};
                std::array<xmesh::geometry::Vec3, 8> place{};
                std::size_t within = 0;

                for (std::size_t c = 0; c < 8; ++c) {
                    at[c] = grid.index(x + (c & 1), y + ((c >> 1) & 1), z + ((c >> 2) & 1));
                    if (field[at[c]] > 0) ++within;
                }
                if (within == 0 || within == 8) continue;
                for (std::size_t c = 0; c < 8; ++c)
                    place[c] = grid.point(x + (c & 1), y + ((c >> 1) & 1), z + ((c >> 2) & 1));

                const auto crossing = [&](const std::size_t a, const std::size_t b) { // xstyle: ignore CPP-AUTO (closure over locals: its type cannot be written)
                    const std::uint64_t key = (static_cast<std::uint64_t>(std::min(at[a], at[b])) << 32) | std::max(at[a], at[b]);
                    const auto [found, added] = points.try_emplace(key, static_cast<std::uint32_t>(mesh.positions.size()));

                    if (added) {
                        const double share = static_cast<double>(field[at[a]]) / (static_cast<double>(field[at[a]]) - field[at[b]]);

                        mesh.positions.push_back(place[a] + (place[b] - place[a]) * share);
                    }
                    return found->second;
                };

                for (const std::array<std::size_t, 4>& tetrahedron: TETRAHEDRA) {
                    std::vector<std::size_t> in;
                    std::vector<std::size_t> out;

                    for (const std::size_t c: tetrahedron)
                        (field[at[c]] > 0 ? in : out).push_back(c);
                    if (in.empty() || out.empty()) continue;

                    xmesh::geometry::Vec3 outward;
                    std::vector<xmesh::mesh::Triangle> faces;

                    for (const std::size_t c: out)
                        outward = outward + place[c] * (1.0 / static_cast<double>(out.size()));
                    for (const std::size_t c: in)
                        outward = outward - place[c] * (1.0 / static_cast<double>(in.size()));
                    if (in.size() == 1) {
                        faces.push_back({crossing(in[0], out[0]), crossing(in[0], out[1]), crossing(in[0], out[2])});
                    } else if (out.size() == 1) {
                        faces.push_back({crossing(in[0], out[0]), crossing(in[1], out[0]), crossing(in[2], out[0])});
                    } else {
                        const std::uint32_t first = crossing(in[0], out[0]);
                        const std::uint32_t third = crossing(in[1], out[1]);

                        faces.push_back({first, crossing(in[0], out[1]), third});
                        faces.push_back({first, third, crossing(in[1], out[0])});
                    }
                    for (xmesh::mesh::Triangle& t: faces) {
                        const xmesh::geometry::Vec3 normal = cross(mesh.positions[t[1]] - mesh.positions[t[0]], mesh.positions[t[2]] - mesh.positions[t[0]]);

                        if (dot(normal, outward) < 0) std::swap(t[1], t[2]);
                        mesh.triangles.push_back(t);
                    }
                }
            }
        }
    }
    return mesh;
}

_nodiscard xmesh::mesh::Mesh xmesh::mesh::make_solid(const xmesh::mesh::Mesh& source, const xmesh::mesh::Solid& options)
{
    if (source.positions.empty()) return {};

    const xmesh::mesh::Bounds box = xmesh::mesh::bounds(source);
    const xmesh::geometry::Vec3 extent = box.size();
    const double longest = std::max({extent.x, extent.y, extent.z});

    if (longest <= 0) return {};

    const std::size_t resolution = std::clamp(options.resolution, std::size_t{16}, std::size_t{400});
    const double radius = std::max(1.0, std::ceil(options.gap * static_cast<double>(resolution) * 0.5));
    const std::size_t margin = static_cast<std::size_t>(radius) + 3;
    Grid grid;

    grid.cell = longest / static_cast<double>(resolution);
    grid.origin = box.low - xmesh::geometry::Vec3{1.0, 1.0, 1.0} * (grid.cell * static_cast<double>(margin));
    for (int axis = 0; axis < 3; ++axis)
        grid.size[static_cast<std::size_t>(axis)] = static_cast<std::size_t>(std::ceil(extent.at(axis) / grid.cell)) + margin * 2 + 1;

    const std::vector<float> walled = distances(walls(source, grid), grid);
    std::vector<float> field = distances(flood(walled, radius, grid), grid);

    // Back from the outside by what the walls were thickened
    for (float& value: field)
        value = static_cast<float>(std::sqrt(static_cast<double>(value)) - (radius + 0.5));

    xmesh::mesh::Mesh mesh = contour(field, grid);

    xmesh::mesh::smooth(mesh, 5);
    mesh.scaled = source.scaled;
    if (source.colored() && !mesh.positions.empty()) {
        const xmesh::geometry::PointTree tree(source.positions);

        for (const xmesh::geometry::Vec3& p: mesh.positions) {
            const std::optional<xmesh::geometry::Nearest> nearest = tree.nearest(p);

            mesh.colors.push_back(source.colors[nearest ? nearest->index : 0]);
        }
    }
    return mesh;
}
