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
##  @file web.cpp

File Description:
##  Loopback server of the web viewer: a one time link gives the session
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/ui/Interrupt.hpp"
#include "x/web/assets/serve.hpp"
#include "x/net/http/Access.hpp"
#include "x/net/http/Server.hpp"
#include "xmesh/ui/web/web.hpp"
#include "xmesh/ui/web/Api.hpp"
#include "x/net/loop/Loop.hpp"
#include "web_pack/xmesh.hpp"
#include <iostream>
#include <thread>
#include <chrono>

// The link is copied by hand: time to do it
static constexpr std::chrono::seconds LINK_LIFETIME{600};

int xmesh::ui::run_web(xmesh::project::Context& context, const std::string& project, const int port)
{
    if (port < 0 || port > 65535) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "port: 0 to 65535");

    xmesh::ui::Api api(context);
    x::net::Access access("xmesh_session", LINK_LIFETIME);
    x::web::Assets assets;
    x::net::Loop loop;
    x::net::Server server(loop);
    x::net::ServerOptions options;

    assets.add(x::web::app::xmesh());
    assets.addLibrary();

    server.route("GET", "/api/*", [&access, &api](const x::net::Request& request) {
        return access.allows(request) ? api.handle(request) : x::net::Response::error(403);
    });
    server.route("POST", "/api/*", [&access, &api](const x::net::Request& request) {
        return access.allows(request) ? api.handle(request) : x::net::Response::error(403);
    });
    server.fallback([&access, &assets](const x::net::Request& request) {
        // Another name resolved to this computer (DNS rebinding) gets nothing
        if (!access.hostAllowed(request.header("host"))) return x::net::Response::error(403);

        const std::optional<std::string> ticket = request.parameter("ticket");

        if (!ticket) return x::web::respond(assets, request);

        const std::optional<std::string> session = access.redeem(*ticket);
        const std::string name = request.parameter("project").value_or("");

        if (!session) return x::net::Response::error(403);
        return x::net::Response{303, "text/plain; charset=utf-8", "", {
            {"Set-Cookie", access.setCookie(*session)},
            {"Location", name.empty() ? "/" : "/#" + name},
        }, {}};
    });

    options.port = static_cast<std::uint16_t>(port);
    server.listen(options);
    access.bind(server.port());

    std::string link = "http://127.0.0.1:" + std::to_string(server.port()) + "/?ticket=" + access.issueTicket();
    const xmesh::ui::Interrupt interrupt;

    // A project name has no character to escape
    if (!project.empty()) link += "&project=" + project;
    std::cout << "open (works once, 10 minutes): " << link << std::endl
        << "stop with Ctrl+C" << std::endl;
    loop.start();
    while (!interrupt.asked())
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    access.revoke();
    loop.invoke([&server] {server.stop();});
    loop.stop();
    return OK;
}
