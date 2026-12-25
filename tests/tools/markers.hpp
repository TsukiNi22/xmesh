/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file markers.hpp

File Description:
##  Rendered photos of a printed marker, of known corners
\**************************************************************/

#ifndef TESTS_MARKERS_H
    #define TESTS_MARKERS_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    /* type */
    #include <opencv2/objdetect/aruco_detector.hpp> // cv::aruco::getPredefinedDictionary, generateImageMarker
    #include <opencv2/imgcodecs.hpp>                // cv::imwrite
    #include <opencv2/imgproc.hpp>                  // cv::resize, cv::GaussianBlur
    #include <filesystem>                           // std::filesystem::path
    #include <cstdint>                              // std::uint8_t
    #include <cmath>                                // std::cos, std::sin, std::abs, std::floor

namespace tests::tools { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// Where the black square is in the photo, pixels as COLMAP counts them (first pixel centre at 0.5)
struct Print {
    double x = 0; // centre
    double y = 0;
    double side = 0; // 0: no marker in the photo
    double angle = 0; // radians, clockwise on the photo
    int id = 0;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Writes a photo of the marker: drawn 4 times larger then averaged, with a blur as a lens gives
inline void photograph(const std::filesystem::path& file, const int width, const int height, const tests::tools::Print& print,
    const double blur = 1.5)
{
    constexpr int fine = 4;
    constexpr int cells = 6; // 4x4 bits with their black border
    cv::Mat bits;
    cv::Mat drawn(height * fine, width * fine, CV_8UC1, cv::Scalar(110));

    cv::aruco::generateImageMarker(cv::aruco::getPredefinedDictionary(cv::aruco::DICT_4X4_50), print.id, cells, bits, 1);

    const double cos = std::cos(print.angle);
    const double sin = std::sin(print.angle);
    const double half = print.side / 2;
    const double margin = half + print.side / cells; // white paper around, one cell

    for (int v = 0; v < drawn.rows && print.side > 0; ++v) {
        for (int u = 0; u < drawn.cols; ++u) {
            const double dx = (u + 0.5) / fine - print.x;
            const double dy = (v + 0.5) / fine - print.y;
            const double a = cos * dx + sin * dy; // in the frame of the marker
            const double b = cos * dy - sin * dx;

            if (std::abs(a) >= margin || std::abs(b) >= margin) continue;
            if (std::abs(a) >= half || std::abs(b) >= half) {
                drawn.at<std::uint8_t>(v, u) = 215;
                continue;
            }

            const int column = static_cast<int>(std::floor((a + half) / print.side * cells));
            const int row = static_cast<int>(std::floor((b + half) / print.side * cells));

            drawn.at<std::uint8_t>(v, u) = bits.at<std::uint8_t>(row, column) > 127 ? 215 : 30;
        }
    }

    cv::Mat photo;

    cv::resize(drawn, photo, cv::Size(width, height), 0, 0, cv::INTER_AREA);
    if (blur > 0) cv::GaussianBlur(photo, photo, cv::Size(), blur);
    std::filesystem::create_directories(file.parent_path());
    (void)cv::imwrite(file.string(), photo);
}

} // namespace end

#endif /* TESTS_MARKERS_H */
