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
##  @file node.cpp

File Description:
##  The approvals are asked on this thread: the node is never blocked by a question
##  and prints nothing while one is open
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/term/tui/terminal/ITerminal.hpp"
#include "xmesh/core/compute/runner.hpp"
#include "x/security/pairing/Qr.hpp"
#include "xmesh/ui/Interrupt.hpp"
#include "x/web/assets/serve.hpp"
#include "xmesh/ui/tty/node.hpp"
#include "web_pack/xmesh.hpp"
#include "x/term/console.hpp"
#include <functional>
#include <iostream>
#include <optional>
#include <utility>
#include <csignal>
#include <thread>
#include <chrono>
#include <mutex>
#include <map>

struct Question {
    x::security::Device device;
    std::function<void(const xmesh::compute::Answer)> answer;
};

// Whose question it is, the words of the client between quotes
_nodiscard static std::string named(const x::security::Device& device)
{
    return "\"" + device.name + "\" (" + device.os + ") at " + device.address;
}

// Asked on this terminal, which is one. Throws CliTTY: it cannot be read
_nodiscard static xmesh::compute::Answer ask_terminal(const x::security::Device& device, const std::stop_token& stop)
{
    x::term::RawConsole console;
    std::string before;

    // What was typed before the question never answers it
    do {
        before.clear();
        if (!console.read(before, std::chrono::milliseconds(0))) return xmesh::compute::Answer::No;
    } while (!before.empty());
    console.write("\r\nnew device " + named(device) + " gave the code. Accept it? [y/N] ("
        + std::to_string(XMESH_APPROVAL_WAIT.count()) + " s) ");

    const xmesh::compute::Typed typed = [&console](std::string& out, const std::chrono::milliseconds wait) {
        if (!console.read(out, wait)) return false;
        if (out.find('\x03') == std::string::npos) return true;
        (void)std::raise(SIGINT); // Ctrl+C is no signal in raw mode
        return false;
    };
    const xmesh::compute::Answer answer = xmesh::compute::read_answer(typed,
        [&console](std::string_view bytes) {console.write(bytes);}, XMESH_APPROVAL_WAIT, stop);

    console.write(answer == xmesh::compute::Answer::Yes ? "\r\naccepted\r\n" : "\r\nrefused\r\n");
    return answer;
}

static void show_pairing(xmesh::compute::Node& node)
{
    const std::vector<std::string> addresses = node.addresses();

    if (addresses.empty()) {
        std::cout << "no network address: connect this computer to the network of the phone" << std::endl;
        return;
    }

    const std::string link = node.link(addresses.front());
    const std::optional<x::security::Qr> qr = x::security::Qr::encode(link);

    if (qr) std::cout << qr->terminal();
    std::cout << "code " << node.code().display() << "  certificate " << node.fingerprint() << std::endl;
    std::cout << "link " << link << std::endl;
    for (const std::string& address: addresses)
        std::cout << "web  https://" << address << ":" << node.port() << "/" << std::endl;
}

int xmesh::ui::run_node(const xmesh::project::Context& context, const xmesh::compute::NodeOptions& options)
{
    std::mutex lock; // the question, and what is printed
    std::optional<Question> question; // the node asks one at a time
    std::string held; // printed after the question
    bool asking = false;
    bool renewed = false; // the code changed during the question
    const bool terminal = x::term::is_terminal();
    std::map<std::string, std::string, std::less<>> shown; // <job, last line>
    x::web::Assets assets;

    assets.add(x::web::app::xmesh());
    assets.addLibrary();

    xmesh::compute::Node node(options, xmesh::compute::make_builder(context),
        [&lock, &question, terminal](const x::security::Device& device, std::function<void(const xmesh::compute::Answer)> answer) {
            const std::lock_guard guard(lock);

            if (terminal) {
                question = Question{device, std::move(answer)};
                return;
            }
            std::cout << "refused " << named(device) << ": no terminal to ask (--no-confirm: the code alone)" << std::endl;
            answer(xmesh::compute::Answer::Nobody);
        });

    node.setReport([&lock, &shown, &held, &asking](const xmesh::compute::QueuedJob& job) {
        const std::lock_guard guard(lock);
        std::string line = std::string(xmesh::compute::state_name(job.state)) + " " + job.step;

        if (!job.error.empty()) line += ": " + job.error;
        if (shown[job.id] == line) return; // the progress of a step is not printed
        shown[job.id] = line;

        const std::string said = "job " + job.id + " (" + job.name + "): " + line;

        if (asking) held += said + "\n";
        else std::cout << said << std::endl;
    });
    node.code().setListener([&lock, &node, &asking, &renewed](const std::string&) {
        const std::lock_guard guard(lock);

        if (asking) {
            renewed = true;
            return;
        }
        std::cout << std::endl << "new pairing code" << std::endl;
        show_pairing(node);
    });

    const xmesh::ui::Interrupt interrupt;

    node.start([&assets](const x::net::Request& request) {return x::web::respond(assets, request);});
    {
        const std::lock_guard guard(lock);

        show_pairing(node);
        std::cout << "stop with Ctrl+C" << std::endl;
        if (options.confirm && !terminal)
            std::cout << "no terminal to ask: a new device is refused (start it in a terminal, or --no-confirm)" << std::endl;
    }
    while (!interrupt.asked()) {
        std::optional<Question> next;

        {
            const std::lock_guard guard(lock);

            next.swap(question);
            asking = next.has_value();
        }
        if (!next) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            continue;
        }

        xmesh::compute::Answer answer = xmesh::compute::Answer::Nobody;

        try {
            answer = ask_terminal(next->device, interrupt.token());
        } catch (const utils::exception::IException& e) {
            std::cerr << e.formated() << std::endl;
        }
        next->answer(answer);

        const std::lock_guard guard(lock);

        asking = false;
        std::cout << held << std::flush;
        held.clear();
        if (renewed) {
            std::cout << std::endl << "new pairing code" << std::endl;
            show_pairing(node);
        }
        renewed = false;
    }
    node.code().setListener({});
    node.stop();
    return OK;
}
