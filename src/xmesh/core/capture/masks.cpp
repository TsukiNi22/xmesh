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
##  @file masks.cpp

File Description:
##  Masks named as COLMAP looks for them, and the painted copies for the dense reconstruction
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/vision/vision.hpp"
#include "xmesh/core/capture/masks.hpp"
#include "x/app/text.hpp"
#include <algorithm>
#include <string>

static std::filesystem::path mask_of(const xmesh::capture::Capture& capture, const std::string& image)
{
    return capture.masks() / (image + ".png");
}

void xmesh::capture::set_background(const xmesh::capture::Capture& capture, const std::filesystem::path& photo)
{
    if (!xmesh::capture::is_photo(photo))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "not a photo: " + photo.string());
    if (!std::filesystem::is_regular_file(photo))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no photo there: " + photo.string());

    const std::filesystem::path former = capture.background();
    const std::filesystem::path next = capture.folder / ("background" + x::app::lower(photo.extension().string()));

    // Copied aside first: the former background stays when the copy fails, or is the photo given
    const std::filesystem::path aside = capture.folder / "background.new";

    (void)std::filesystem::copy_file(photo, aside, std::filesystem::copy_options::overwrite_existing);
    if (!former.empty()) (void)std::filesystem::remove(former);
    std::filesystem::rename(aside, next);
}

std::size_t xmesh::capture::make_masks(const xmesh::capture::Capture& capture, const bool replace, const xmesh::capture::MaskProgress& progress,
    const std::stop_token& stop)
{
    const std::vector<std::string> images = xmesh::capture::list_images(capture);
    const std::filesystem::path background = capture.background();
    std::size_t written = 0;

    (void)std::filesystem::create_directories(capture.masks());
    for (std::size_t i = 0; i < images.size() && !stop.stop_requested(); ++i) {
        if (progress) progress(i, images.size());
        if (!replace && std::filesystem::exists(mask_of(capture, images[i]))) continue;
        xmesh::vision::write_mask(capture.images() / images[i], background, mask_of(capture, images[i]));
        ++written;
    }
    return written;
}

_nodiscard bool xmesh::capture::all_masked(const xmesh::capture::Capture& capture)
{
    const std::vector<std::string> images = xmesh::capture::list_images(capture);

    return !images.empty() && std::all_of(images.begin(), images.end(),
        [&capture](const std::string& image) {return std::filesystem::exists(mask_of(capture, image));});
}

void xmesh::capture::paint_images(const xmesh::capture::Capture& capture, const std::filesystem::path& folder, const std::stop_token& stop)
{
    (void)std::filesystem::create_directories(folder);
    for (const std::string& image: xmesh::capture::list_images(capture)) {
        if (stop.stop_requested()) return;
        xmesh::vision::paint_masked(capture.images() / image, mask_of(capture, image), folder / image);
    }
}
