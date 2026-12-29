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
##  @file link.cpp

File Description:
##  Sending a scan to a node and fetching its model, and the devices of this node
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/security/pairing/DeviceRegistry.hpp"
#include "x/security/pairing/KnownHosts.hpp"
#include "xmesh/core/project/Project.hpp"
#include "xmesh/core/compute/Client.hpp"
#include "xmesh/core/compute/Node.hpp"
#include "xmesh/ui/Interrupt.hpp"
#include "xmesh/ui/tty/node.hpp"
#include "x/app/paths/files.hpp"
#include "xmesh/app/link.hpp"
#include "x/app/system.hpp"
#include <iostream>

static constexpr const char* NODE_USAGE = "host[:port] or the xmesh:// link of the node";

static void say_waiting(void)
{
    std::cerr << "confirm on the PC: answer y in the terminal of xmesh serve" << std::endl;
}

[[noreturn]] static void wrong(const std::string& usage)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "usage: xmesh " + usage);
}

static std::filesystem::path known_nodes(const xmesh::project::Context& context)
{
    x::app::make_private_folder(context.paths.data());
    return context.paths.data() / "known_nodes.json";
}

static xmesh::compute::Target target_of(const xmesh::app::Options& options, const std::string& text)
{
    std::optional<xmesh::compute::Target> target = xmesh::compute::parse_target(text);

    if (!target) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
        std::string("expected ") + NODE_USAGE + ", not " + text);
    if (!options.code.empty()) target->code = options.code;
    return *target;
}

static void check_free(const std::filesystem::path& file, const bool force)
{
    if (!force && std::filesystem::exists(file))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "the file exists (--force replaces it): " + file.string());
}

static void print_transfer(const char* what, const std::uint64_t done, const std::uint64_t total)
{
    std::cout << '\r' << what << ' ' << (total == 0 ? 100 : done * 100 / total) << '%' << std::flush;
    if (done >= total) std::cout << std::endl;
}

// The line of a transfer under way is left as it is, the next one says where it goes on
static void say_lost(const std::chrono::seconds delay)
{
    std::cerr << "\nconnection lost, trying again in " << delay.count() << " s" << std::endl;
}

static void print_job(const x::app::Value& job)
{
    const std::uint64_t total = job.value("total", std::uint64_t{0});
    const std::string error = job.value("error", "");

    std::cout << job.value("id", "") << "  " << job.value("name", "") << "  " << job.value("state", "");
    if (total != 0) std::cout << ' ' << job.value("done", std::uint64_t{0}) * 100 / total << '%';
    if (const std::string step = job.value("step", ""); !step.empty()) std::cout << "  " << step;
    if (!error.empty()) std::cout << "  " << error;
    std::cout << std::endl;
}

// The model is what matters: a log which cannot be read is only said
static void fetch_log(xmesh::compute::Client& client, const std::string& id, const std::filesystem::path& file)
{
    try {
        client.download(id, file, {}, true);
        std::cout << file.string() << std::endl;
    } catch (const utils::exception::IException& e) {
        std::cerr << "no log: " << e.info() << std::endl;
    }
}

static void fetch(xmesh::compute::Client& client, const std::string& id, const std::filesystem::path& file)
{
    client.download(id, file, [](const std::uint64_t done, const std::uint64_t total) {print_transfer("download", done, total);});
    std::cout << file.string() << std::endl;
    fetch_log(client, id, std::filesystem::path(file).replace_extension(".log"));
}

int xmesh::app::command_serve(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    xmesh::compute::NodeOptions node;

    node.folder = xmesh::compute::node_folder(context.paths.data());
    node.port = static_cast<std::uint16_t>(options.port != 0 ? options.port : context.settings.linkPort);
    node.confirm = options.confirm;
    if (!options.address.empty()) node.address = options.address;
    return xmesh::ui::run_node(context, node);
}

int xmesh::app::command_send(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const std::string usage = "send <project|file.xcap> <node> [model.glb] [--code c] [--force]";

    if (options.targets.size() < 2) wrong(usage);

    const std::filesystem::path source = options.targets[0];
    const xmesh::compute::Target node = target_of(options, options.targets[1]);
    std::filesystem::path archive = source;
    std::string name = source.stem().string();

    if (source.extension() != ".xcap" || !std::filesystem::is_regular_file(source)) {
        const xmesh::project::Project project = xmesh::project::open_project(context.root(), options.targets[0]);

        name = project.name();
        x::app::make_private_folder(context.paths.cache() / "send");
        archive = context.paths.cache() / "send" / (name + ".xcap");
        xmesh::capture::pack_capture(project.capture(), archive, true);
    }

    const std::filesystem::path model = options.targets.size() > 2 ? std::filesystem::path(options.targets[2])
        : std::filesystem::path(name + ".glb");

    check_free(model, options.force); // said before the hours of a build

    xmesh::compute::Client client(known_nodes(context), x::app::host_name());

    client.setWaiting(say_waiting);
    client.setLost(say_lost);
    client.connect(node);

    const std::string id = client.submit(archive,
        [](const std::uint64_t done, const std::uint64_t total) {print_transfer("upload", done, total);});
    const xmesh::ui::Interrupt interrupt;

    std::cout << "job " << id << " on " << client.host() << " (Ctrl+C leaves it running there)" << std::endl;

    const x::app::Value job = client.follow(id, print_job, interrupt.token());
    const std::string state = job.is_object() ? job.value("state", "") : "";

    if (state == "done") {
        fetch(client, id, model);
        return OK;
    }
    if (state == "failed") fetch_log(client, id, std::filesystem::path(model).replace_extension(".log"));
    if (interrupt.asked()) std::cout << "later: xmesh jobs " << node.host << " get " << id << std::endl;
    return KO;
}

int xmesh::app::command_jobs(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const std::string usage = "jobs <node> [cancel|remove <id> | get <id> [model.glb]]";

    if (options.targets.empty()) wrong(usage);

    const xmesh::compute::Target node = target_of(options, options.targets[0]);
    const std::string action = options.targets.size() > 1 ? options.targets[1] : "";
    const std::string id = options.targets.size() > 2 ? options.targets[2] : "";

    if (!action.empty() && ((action != "cancel" && action != "remove" && action != "get") || id.empty())) wrong(usage);

    xmesh::compute::Client client(known_nodes(context), x::app::host_name());

    client.setWaiting(say_waiting);
    client.setLost(say_lost);
    client.connect(node);
    if (action == "get") {
        const std::filesystem::path model = options.targets.size() > 3 ? std::filesystem::path(options.targets[3])
            : std::filesystem::path(id + ".glb");

        check_free(model, options.force);
        fetch(client, id, model);
        return OK;
    }
    if (action == "cancel") client.cancel(id);
    if (action == "remove") client.remove(id);

    const x::app::Value jobs = client.jobs();

    if (options.common.json) std::cout << jobs.dump(2) << std::endl;
    else if (jobs.empty()) std::cout << "no job" << std::endl;
    else for (const x::app::Value& job: jobs)
        print_job(job);
    return OK;
}

int xmesh::app::command_devices(const xmesh::app::Options& options, const xmesh::project::Context& context)
{
    const std::string usage = "devices [revoke|trust|untrust <id> | forget <host:port>]";
    const std::string action = options.targets.empty() ? "" : options.targets[0];
    const std::string id = options.targets.size() > 1 ? options.targets[1] : "";

    if (!action.empty() && id.empty()) wrong(usage);
    if (action == "forget") {
        x::security::KnownHosts(known_nodes(context)).forget(id);
        std::cout << id << " forgotten: the next connection pairs again" << std::endl;
        return OK;
    }

    const std::filesystem::path folder = xmesh::compute::node_folder(context.paths.data());

    x::app::make_private_folder(folder);

    x::security::DeviceRegistry registry(folder);

    registry.load();
    if (!action.empty()) {
        if (!registry.find(id))
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no such device: " + id);
        if (action == "revoke") registry.remove(id);
        else if (action == "trust") registry.setTrusted(id, true);
        else if (action == "untrust") registry.setTrusted(id, false);
        else wrong(usage);
    }
    for (const x::security::Device& device: registry.devices())
        std::cout << device.id << "  " << device.name << "  " << device.kind << "  " << (device.trusted ? "trusted" : "code needed")
            << "  " << device.address << std::endl;
    if (registry.devices().empty()) std::cout << "no paired device" << std::endl;
    return OK;
}
