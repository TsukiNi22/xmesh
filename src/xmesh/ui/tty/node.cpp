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
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/compute/runner.hpp"
#include "x/security/pairing/Qr.hpp"
#include "xmesh/ui/Interrupt.hpp"
#include "x/web/assets/serve.hpp"
#include "xmesh/ui/tty/node.hpp"
#include "web_pack/xmesh.hpp"
#include <functional>
#include <iostream>
#include <utility>
#include <thread>
#include <chrono>
#include <deque>
#include <mutex>
#include <map>

struct Question {
    std::string device;
    std::function<void(const bool)> answer;
};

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
    std::mutex lock; // the questions, and what is printed
    std::deque<Question> questions;
    std::map<std::string, std::string, std::less<>> shown; // <job, last line>
    x::web::Assets assets;

    assets.add(x::web::app::xmesh());
    assets.addLibrary();

    xmesh::compute::Node node(options, xmesh::compute::make_builder(context),
        [&lock, &questions](const x::security::Device& device, std::function<void(const bool)> answer) {
            const std::lock_guard guard(lock);

            questions.push_back({device.name + " (" + device.os + ", " + device.address + ")", std::move(answer)});
        });

    node.setReport([&lock, &shown](const xmesh::compute::QueuedJob& job) {
        const std::lock_guard guard(lock);
        std::string line = std::string(xmesh::compute::state_name(job.state)) + " " + job.step;

        if (!job.error.empty()) line += ": " + job.error;
        if (shown[job.id] == line) return; // the progress of a step is not printed
        shown[job.id] = line;
        std::cout << "job " << job.id << " (" << job.name << "): " << line << std::endl;
    });
    node.code().setListener([&lock, &node](const std::string&) {
        const std::lock_guard guard(lock);

        std::cout << std::endl << "new pairing code" << std::endl;
        show_pairing(node);
    });

    const xmesh::ui::Interrupt interrupt;

    node.start([&assets](const x::net::Request& request) {return x::web::respond(assets, request);});
    {
        const std::lock_guard guard(lock);

        show_pairing(node);
        std::cout << "stop with Ctrl+C" << std::endl;
    }
    while (!interrupt.asked()) {
        Question question;

        {
            const std::lock_guard guard(lock);

            if (!questions.empty()) {
                question = std::move(questions.front());
                questions.pop_front();
            }
        }
        if (!question.answer) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            continue;
        }
        std::cout << "let " << question.device << " send scans to this computer? [y/N] " << std::flush;

        std::string answer;

        question.answer(static_cast<bool>(std::getline(std::cin, answer)) && (answer == "y" || answer == "Y"));
    }
    node.code().setListener({});
    node.stop();
    return OK;
}
