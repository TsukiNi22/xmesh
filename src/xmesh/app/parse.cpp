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
##  @file parse.cpp

File Description:
##  Strict readers: nothing left over is accepted
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/app/parse.hpp"
#include <charconv>
#include <string>
#include <cmath>

[[noreturn]] static void refuse(const std::string& what, std::string_view text)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, what + ": " + std::string(text));
}

static double number(std::string_view text)
{
    double value = 0;
    const std::from_chars_result result = std::from_chars(text.data(), text.data() + text.size(), value);

    if (result.ec != std::errc() || result.ptr != text.data() + text.size() || !std::isfinite(value)) refuse("not a number", text);
    return value;
}

static std::vector<std::string_view> split(std::string_view text, const char separator)
{
    std::vector<std::string_view> parts;

    while (true) {
        const std::size_t end = text.find(separator);

        parts.push_back(text.substr(0, end));
        if (end == std::string_view::npos) break;
        text.remove_prefix(end + 1);
    }
    return parts;
}

_nodiscard double xmesh::app::parse_length(std::string_view text)
{
    double unit = 0.001;
    std::string_view digits = text;

    if (digits.ends_with("mm")) digits.remove_suffix(2);
    else if (digits.ends_with("cm")) {unit = 0.01; digits.remove_suffix(2);}
    else if (digits.ends_with("m"))  {unit = 1.0;  digits.remove_suffix(1);}

    const double value = number(digits) * unit;

    if (!(value > 0)) refuse("a length above 0 is expected", text);
    return value;
}

_nodiscard xmesh::geometry::Vec3 xmesh::app::parse_point(std::string_view text)
{
    const std::vector<std::string_view> parts = split(text, ',');

    if (parts.size() != 3) refuse("a point is x,y,z", text);
    return {number(parts[0]), number(parts[1]), number(parts[2])};
}

_nodiscard std::vector<xmesh::geometry::Vec3> xmesh::app::parse_points(std::string_view text)
{
    std::vector<xmesh::geometry::Vec3> points;

    for (const std::string_view part: split(text, ';'))
        points.push_back(xmesh::app::parse_point(part));
    return points;
}

_nodiscard std::vector<xmesh::scale::Segment> xmesh::app::parse_segments(std::string_view text)
{
    std::vector<xmesh::scale::Segment> segments;

    for (const std::string_view part: split(text, ';')) {
        const std::vector<std::string_view> fields = split(part, ':');

        if (fields.size() != 3) refuse("a segment is x,y,z:x,y,z:length", part);
        segments.push_back({xmesh::app::parse_point(fields[0]), xmesh::app::parse_point(fields[1]), xmesh::app::parse_length(fields[2])});
    }
    return segments;
}
