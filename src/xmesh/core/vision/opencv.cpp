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
##  @file opencv.cpp

File Description:
##  Vision with OpenCV 4.7 or newer
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/vision/vision.hpp"
#include <opencv2/objdetect/aruco_detector.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <cstdio>

static constexpr int WIDTH = 1000; // of the copies measured or segmented

static cv::Mat load(const std::filesystem::path& image, const int flags)
{
    cv::Mat result = cv::imread(image.string(), flags);

    if (result.empty()) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "not an image: " + image.string());
    return result;
}

static cv::Mat reduced(const cv::Mat& image)
{
    if (image.cols <= WIDTH) return image;

    cv::Mat result;
    cv::resize(image, result, cv::Size(WIDTH, image.rows * WIDTH / image.cols), 0, 0, cv::INTER_AREA);
    return result;
}

_nodiscard bool xmesh::vision::available(void) // xstyle: ignore CPP-SINGLE-STATEMENT (variant of this build)
{
    return true;
}

_nodiscard std::optional<double> xmesh::vision::sharpness(const std::filesystem::path& image)
{
    const cv::Mat grey = cv::imread(image.string(), cv::IMREAD_GRAYSCALE);
    cv::Mat edges;
    cv::Scalar mean;
    cv::Scalar deviation;

    if (grey.empty()) return std::nullopt;
    cv::Laplacian(reduced(grey), edges, CV_64F);
    cv::meanStdDev(edges, mean, deviation);
    return deviation[0] * deviation[0];
}

_nodiscard std::vector<xmesh::vision::Marker> xmesh::vision::find_markers(const std::filesystem::path& image)
{
    const cv::Mat grey = load(image, cv::IMREAD_GRAYSCALE);
    cv::aruco::DetectorParameters parameters;

    parameters.cornerRefinementMethod = cv::aruco::CORNER_REFINE_SUBPIX;

    const cv::aruco::ArucoDetector detector(cv::aruco::getPredefinedDictionary(cv::aruco::DICT_4X4_50), parameters);
    std::vector<std::vector<cv::Point2f>> corners;
    std::vector<int> ids;
    std::vector<xmesh::vision::Marker> markers;

    detector.detectMarkers(grey, corners, ids);
    for (std::size_t i = 0; i < ids.size(); ++i) {
        xmesh::vision::Marker marker;

        marker.id = ids[i];
        // OpenCV puts the centre of the first pixel at 0, COLMAP at 0.5
        for (std::size_t c = 0; c < 4; ++c)
            marker.corners[c] = {corners[i][c].x + 0.5, corners[i][c].y + 0.5};
        markers.push_back(marker);
    }
    return markers;
}

_nodiscard std::string xmesh::vision::marker_svg(const int id, const double size)
{
    constexpr int cells = 6; // 4 bits and the black border
    cv::Mat bits;
    char line[200];

    if (id < 0 || id >= 50) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "marker id from 0 to 49");
    if (size < 20 || size > 500) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "marker size from 20 to 500 mm");
    cv::aruco::generateImageMarker(cv::aruco::getPredefinedDictionary(cv::aruco::DICT_4X4_50), id, cells, bits, 1);

    // A white margin of one cell around: the detector needs it
    const double cell = size / cells;
    const double page = size + 2 * cell;

    (void)std::snprintf(line, sizeof(line),
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.3fmm\" height=\"%.3fmm\" viewBox=\"0 0 %.3f %.3f\">\n",
        page, page + 10, page, page + 10);

    std::string svg = line;

    (void)std::snprintf(line, sizeof(line), "<rect width=\"%.3f\" height=\"%.3f\" fill=\"#fff\"/>\n", page, page + 10);
    svg += line;
    for (int y = 0; y < cells; ++y) {
        for (int x = 0; x < cells; ++x) {
            if (bits.at<std::uint8_t>(y, x) > 127) continue;
            (void)std::snprintf(line, sizeof(line), "<rect x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\" fill=\"#000\"/>\n",
                cell * (x + 1), cell * (y + 1), cell, cell);
            svg += line;
        }
    }
    (void)std::snprintf(line, sizeof(line),
        "<text x=\"%.3f\" y=\"%.3f\" font-family=\"sans-serif\" font-size=\"4\" text-anchor=\"middle\">xmesh marker %d, %.1f mm, print at 100%%</text>\n",
        page / 2, page + 5, id, size);
    svg += line;
    return svg + "</svg>\n";
}

void xmesh::vision::write_mask(const std::filesystem::path& image, const std::filesystem::path& background, const std::filesystem::path& mask)
{
    const cv::Mat full = load(image, cv::IMREAD_COLOR);
    const cv::Mat small = reduced(full);
    cv::Mat result;

    if (!background.empty()) {
        cv::Mat empty;
        cv::Mat difference;
        cv::Mat channels[3];

        cv::resize(load(background, cv::IMREAD_COLOR), empty, small.size(), 0, 0, cv::INTER_AREA);
        cv::absdiff(small, empty, difference);
        cv::split(difference, channels); // xstyle: ignore CPP-UNCHECKED-RETURN (cv::split returns nothing)
        result = cv::max(channels[0], cv::max(channels[1], channels[2]));
        cv::threshold(result, result, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
    } else {
        // The object is in the middle: GrabCut from a frame of 10 % around it
        cv::Mat labels;
        cv::Mat background_model;
        cv::Mat foreground_model;
        const cv::Rect frame(small.cols / 10, small.rows / 10, small.cols * 8 / 10, small.rows * 8 / 10);

        cv::grabCut(small, labels, frame, background_model, foreground_model, 5, cv::GC_INIT_WITH_RECT);
        result = (labels == cv::GC_FGD) | (labels == cv::GC_PR_FGD);
    }

    // Holes and specks out, then a margin: a mask too tight eats the edges of the object
    const cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(7, 7));

    cv::morphologyEx(result, result, cv::MORPH_OPEN, kernel);
    cv::morphologyEx(result, result, cv::MORPH_CLOSE, kernel);
    cv::dilate(result, result, kernel);
    cv::resize(result, result, full.size(), 0, 0, cv::INTER_NEAREST);
    if (!cv::imwrite(mask.string(), result))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "can't write " + mask.string());
}
