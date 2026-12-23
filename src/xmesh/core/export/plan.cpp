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
##  @file plan.cpp

File Description:
##  Layout of a floor plan on an A4 page, drawn with lines and labels in SVG or PDF
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/mesh/measure.hpp"
#include "xmesh/core/export/plan.hpp"
#include "x/app/paths/files.hpp"
#include "x/app/text.hpp"
#include <algorithm>
#include <format>
#include <array>
#include <cmath>

// Millimetres of the page
static constexpr double LONG_SIDE = 297.0;
static constexpr double SHORT_SIDE = 210.0;
static constexpr double MARGIN = 18.0;
static constexpr double FOOTER = 16.0;
static constexpr double BAR = 50.0; // most length of the scale bar
static constexpr double TEXT = 3.2;
// Walls this long get their length written, metres
static constexpr double LABELLED = 1.0;
static constexpr std::array<double, 10> SCALES = {1, 2, 5, 10, 20, 50, 100, 200, 500, 1000};

struct Stroke {
    xmesh::mesh::Outline points; // millimetres from the top left of the page
    bool wall = false;
};

struct Label {
    xmesh::mesh::Point2 at; // centre of the baseline
    std::string text;
};

struct Page {
    double width = LONG_SIDE;
    double height = SHORT_SIDE;
    std::vector<Stroke> strokes;
    std::vector<Label> labels;
};

static Page layout(const xmesh::mesh::FloorPlan& plan)
{
    const double width = plan.high.x - plan.low.x;
    const double depth = plan.high.y - plan.low.y;
    Page page;

    if (depth > width) std::swap(page.width, page.height);

    const double room_x = page.width - 2 * MARGIN;
    const double room_y = page.height - 2 * MARGIN - FOOTER;
    // Millimetres of page for one unit of the model
    const double fit = std::min(width > 0 ? room_x / width : room_y, depth > 0 ? room_y / depth : room_x);
    double factor = fit;
    double ratio = 0.0;

    if (plan.scaled) {
        const auto found = std::find_if(SCALES.begin(), SCALES.end(), [fit](const double s) {return 1000.0 / s <= fit;});

        ratio = found == SCALES.end() ? SCALES.back() : *found;
        factor = std::min(fit, 1000.0 / ratio);
    }

    const xmesh::mesh::Point2 origin = {MARGIN + (room_x - width * factor) / 2, MARGIN + (room_y - depth * factor) / 2};
    const auto placed = [&](const xmesh::mesh::Point2& p) { // xstyle: ignore CPP-AUTO (lambda: its type cannot be written)
        return xmesh::mesh::Point2{origin.x + (p.x - plan.low.x) * factor, origin.y + (p.y - plan.low.y) * factor};
    };

    for (const xmesh::mesh::Outline& wall: plan.walls) {
        Stroke stroke{{}, true};

        for (const xmesh::mesh::Point2& p: wall)
            stroke.points.push_back(placed(p));
        page.strokes.push_back(std::move(stroke));
        if (!plan.scaled) continue;
        for (std::size_t i = 1; i < wall.size(); ++i) {
            const double length = std::hypot(wall[i].x - wall[i - 1].x, wall[i].y - wall[i - 1].y);

            if (length < LABELLED) continue;

            const xmesh::mesh::Point2 middle = placed({(wall[i].x + wall[i - 1].x) / 2, (wall[i].y + wall[i - 1].y) / 2});

            page.labels.push_back({{middle.x, middle.y - 1.0}, xmesh::mesh::length_text(length, true)});
        }
    }

    // Overall width above the plan, overall depth at its left
    const double top = origin.y - 6.0;
    const double left = origin.x - 6.0;
    const double right = origin.x + width * factor;
    const double bottom = origin.y + depth * factor;

    page.strokes.push_back({{{origin.x, top}, {right, top}}});
    page.strokes.push_back({{{origin.x, top - 1.5}, {origin.x, top + 1.5}}});
    page.strokes.push_back({{{right, top - 1.5}, {right, top + 1.5}}});
    page.labels.push_back({{(origin.x + right) / 2, top - 1.5}, xmesh::mesh::length_text(width, plan.scaled)});
    page.strokes.push_back({{{left, origin.y}, {left, bottom}}});
    page.strokes.push_back({{{left - 1.5, origin.y}, {left + 1.5, origin.y}}});
    page.strokes.push_back({{{left - 1.5, bottom}, {left + 1.5, bottom}}});
    page.labels.push_back({{left, origin.y - 1.5}, xmesh::mesh::length_text(depth, plan.scaled)});

    const double foot = page.height - MARGIN / 2 - 4.0;
    std::string note = "no real scale";

    if (plan.scaled) {
        // The largest round length that fits under the plan
        double length = 100.0;

        for (const double candidate: {100.0, 50.0, 20.0, 10.0, 5.0, 2.0, 1.0, 0.5, 0.2, 0.1, 0.05, 0.02, 0.01}) {
            length = candidate;
            if (candidate * factor <= BAR) break;
        }

        const double end = MARGIN + length * factor;

        page.strokes.push_back({{{MARGIN, foot}, {end, foot}}, true});
        page.strokes.push_back({{{MARGIN, foot - 2}, {MARGIN, foot + 2}}});
        page.strokes.push_back({{{end, foot - 2}, {end, foot + 2}}});
        page.labels.push_back({{(MARGIN + end) / 2, foot - 2.5}, xmesh::mesh::length_text(length, true)});
        note = std::format("1:{:.0f}, cut {} above the floor, not a surveyed plan",
            1000.0 / factor, xmesh::mesh::length_text(plan.cut, true));
    }
    page.labels.push_back({{page.width / 2, foot + 5.0}, note});
    return page;
}

_nodiscard std::string xmesh::io::write_plan_svg(const xmesh::mesh::FloorPlan& plan)
{
    const Page page = layout(plan);
    std::string out = std::format("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{0}mm\" height=\"{1}mm\" viewBox=\"0 0 {0} {1}\">\n",
        page.width, page.height);

    out += std::format("<rect width=\"{}\" height=\"{}\" fill=\"#fff\"/>\n", page.width, page.height);
    out += "<g fill=\"none\" stroke=\"#000\" stroke-linecap=\"round\" stroke-linejoin=\"round\">\n";
    for (const Stroke& stroke: page.strokes) {
        out += std::format("<polyline stroke-width=\"{}\" points=\"", stroke.wall ? 0.7 : 0.25);
        for (const xmesh::mesh::Point2& p: stroke.points)
            out += std::format("{:.2f},{:.2f} ", p.x, p.y);
        out += "\"/>\n";
    }
    out += std::format("</g>\n<g font-family=\"Helvetica, Arial, sans-serif\" font-size=\"{}\" text-anchor=\"middle\">\n", TEXT);
    // Only figures and fixed words: nothing to escape
    for (const Label& label: page.labels)
        out += std::format("<text x=\"{:.2f}\" y=\"{:.2f}\">{}</text>\n", label.at.x, label.at.y, label.text);
    out += "</g>\n</svg>\n";
    return out;
}

_nodiscard std::string xmesh::io::write_plan_pdf(const xmesh::mesh::FloorPlan& plan)
{
    const Page page = layout(plan);
    const double point = 72.0 / 25.4; // PDF units in one millimetre
    const double size = TEXT * point;
    std::string drawing = "1 j 1 J\n";

    // The y of a PDF goes up
    const auto x = [point](const double value) {return value * point;}; // xstyle: ignore CPP-AUTO (lambda: its type cannot be written)
    const auto y = [point, &page](const double value) {return (page.height - value) * point;}; // xstyle: ignore CPP-AUTO (lambda: its type cannot be written)

    for (const Stroke& stroke: page.strokes) {
        drawing += std::format("{:.2f} w\n", (stroke.wall ? 0.7 : 0.25) * point);
        for (std::size_t i = 0; i < stroke.points.size(); ++i)
            drawing += std::format("{:.2f} {:.2f} {}\n", x(stroke.points[i].x), y(stroke.points[i].y), i == 0 ? "m" : "l");
        drawing += "S\n";
    }
    for (const Label& label: page.labels) {
        // Helvetica is not embedded: half of the size per character is close enough to centre figures
        const double half = static_cast<double>(label.text.size()) * size * 0.25;

        drawing += std::format("BT /F1 {:.2f} Tf {:.2f} {:.2f} Td ({}) Tj ET\n", size, x(label.at.x) - half, y(label.at.y), label.text);
    }

    const std::array<std::string, 5> objects = {
        "<< /Type /Catalog /Pages 2 0 R >>",
        "<< /Type /Pages /Kids [3 0 R] /Count 1 >>",
        std::format("<< /Type /Page /Parent 2 0 R /MediaBox [0 0 {:.2f} {:.2f}] /Contents 4 0 R "
            "/Resources << /Font << /F1 5 0 R >> >> >>", x(page.width), x(page.height)),
        std::format("<< /Length {} >>\nstream\n{}endstream", drawing.size(), drawing),
        "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>",
    };
    std::string out = "%PDF-1.4\n";
    std::array<std::size_t, 5> offsets = {};

    for (std::size_t i = 0; i < objects.size(); ++i) {
        offsets[i] = out.size();
        out += std::format("{} 0 obj\n{}\nendobj\n", i + 1, objects[i]);
    }

    const std::size_t table = out.size();

    out += std::format("xref\n0 {}\n0000000000 65535 f \n", objects.size() + 1);
    for (const std::size_t offset: offsets)
        out += std::format("{:010} 00000 n \n", offset);
    out += std::format("trailer\n<< /Size {} /Root 1 0 R >>\nstartxref\n{}\n%%EOF\n", objects.size() + 1, table);
    return out;
}

void xmesh::io::save_plan(const xmesh::mesh::FloorPlan& plan, const std::filesystem::path& file, const bool replace)
{
    const std::string extension = x::app::lower(file.extension().string());
    std::string data;

    if (extension == ".svg") data = xmesh::io::write_plan_svg(plan);
    else if (extension == ".pdf") data = xmesh::io::write_plan_pdf(plan);
    else throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "the plan is a .svg or a .pdf: " + file.string());
    if (!replace && std::filesystem::exists(file))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "the file exists: " + file.string());
    x::app::write_file(file, data, x::app::Access::Shared);
}
