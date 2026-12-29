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
##  @file HttpApi.cpp

File Description:
##  Errors as {"error"}: 401 without a valid token, 404 unknown route, 400 refused request. A file which
##  cannot be read (404) or an offset past its end (400) is told by its status
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/compute/protocol.hpp"
#include "xmesh/core/compute/HttpApi.hpp"
#include <charconv>
#include <utility>

static constexpr std::string_view BEARER = "Bearer ";

// The part of the path after `prefix`, empty: another route
static std::string tail(const std::string& path, std::string_view prefix)
{
    return path.starts_with(prefix) ? path.substr(prefix.size()) : "";
}

static x::net::Response failure(const std::string& reason, const int status)
{
    return x::net::Response::json({{"error", reason}}, status);
}

static std::optional<std::uint64_t> number(const std::string& text)
{
    std::uint64_t value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);

    if (error != std::errc{} || end != text.data() + text.size()) return std::nullopt;
    return value;
}

// From the offset of the request (the start without one), CHUNK bytes at most: read by the server as it sends
static x::net::Response piece(const std::filesystem::path& file, const std::string& type, const x::net::Request& request)
{
    const std::optional<std::uint64_t> offset = number(request.parameter("offset").value_or("0"));

    if (!offset) return failure("offset expected", 400);

    x::net::Response response = x::net::Response::fromFile(file, type, *offset, xmesh::compute::CHUNK);

    if (response.status == 200) response.headers = {{"Cache-Control", "no-store"}, {"X-File-Size", std::to_string(std::filesystem::file_size(file))}};
    return response;
}

_nodiscard std::optional<std::string> xmesh::compute::HttpApi::device_(const x::net::Request& request) const
{
    const std::string_view header = request.header("authorization");

    if (!header.starts_with(BEARER)) return std::nullopt;

    const std::optional<std::string> device = this->_services.tokens.device(header.substr(BEARER.size()));

    if (!device) return std::nullopt;

    const std::optional<x::security::Device> known = this->_services.registry.find(*device);

    if (!known || known->banned) return std::nullopt;
    return device;
}

_nodiscard x::net::Response xmesh::compute::HttpApi::handle(const x::net::Request& request)
{
    const std::optional<std::string> device = this->device_(request);

    if (!device) return failure("authentication needed", 401);
    try {
        return this->route_(request, *device);
    } catch (const utils::exception::IException& e) {
        return failure(e.info(), 400);
    } catch (const std::exception&) { // not JSON, or a value of the wrong type
        return failure("malformed request", 400);
    }
}

_nodiscard x::net::Response xmesh::compute::HttpApi::route_(const x::net::Request& request, const std::string& device)
{
    const bool post = request.method == "POST";

    if (post && request.path == "/api/upload") {
        const x::app::Value body = x::app::Value::parse(request.body);
        const xmesh::compute::Upload upload = this->_services.uploads.begin(device, body.value("name", ""),
            body.value("size", std::uint64_t{0}), body.value("sha256", ""));

        return x::net::Response::json({{"id", upload.id}, {"offset", upload.received}, {"chunk", xmesh::compute::CHUNK}});
    }
    if (const std::string id = tail(request.path, "/api/upload/"); post && !id.empty()) {
        const std::optional<std::uint64_t> offset = number(request.parameter("offset").value_or(""));

        if (!offset) return failure("offset expected", 400);

        const std::optional<xmesh::compute::Upload> upload = this->_services.uploads.find(id, device);

        // A piece whose answer was lost: the client goes on from the offset given
        if (upload && *offset != upload->received)
            return x::net::Response::json({{"error", "expected offset " + std::to_string(upload->received)}, {"offset", upload->received}}, 409);
        return x::net::Response::json({{"offset", this->_services.uploads.write(id, device, *offset, request.body)}});
    }
    if (const std::string id = tail(request.path, "/api/finish/"); post && !id.empty()) {
        const xmesh::compute::QueuedJob job = xmesh::compute::submit_upload(this->_services.uploads, this->_services.queue, id, device);

        return x::net::Response::json({{"job", xmesh::compute::job_json(job)}});
    }
    if (const std::string id = tail(request.path, "/api/cancel/"); post && !id.empty())
        this->_services.queue.cancel(id, device);
    else if (const std::string result = tail(request.path, "/api/result/"); !post && !result.empty()) {
        return piece(this->_services.queue.result(result, device), "model/gltf-binary", request);
    } else if (const std::string logged = tail(request.path, "/api/log/"); !post && !logged.empty()) {
        return piece(this->_services.queue.buildLog(logged, device), "text/plain; charset=utf-8", request);
    } else if (post || request.path != "/api/jobs") {
        return failure("unknown route", 404);
    }

    x::app::Value jobs = x::app::Value::array();

    for (const xmesh::compute::QueuedJob& job: this->_services.queue.jobs(device))
        jobs.push_back(xmesh::compute::job_json(job));
    return x::net::Response::json({{"jobs", jobs}});
}
