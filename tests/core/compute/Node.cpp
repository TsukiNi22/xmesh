/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file Node.cpp

File Description:
##  Unit tests of the Node: links of a node on the loopback, in its own temporary folder
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/security/pairing/DeviceRegistry.hpp"
#include "x/security/pairing/ClientAuth.hpp"
#include "xmesh/core/compute/protocol.hpp"
#include "xmesh/core/compute/Client.hpp"
#include "xmesh/core/compute/Node.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/security/tls/Context.hpp"
#include "x/net/http/WebSocket.hpp"
#include "tools/TempDir.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <optional>
#include <chrono>
#include <future>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include <mutex>

using namespace std::chrono_literals;

/* ------------------------------- Tools ------------------------------ */
// What one link received
struct Inbox {
    std::mutex lock;
    std::vector<x::app::Value> messages;
    bool closed = false;
};

// Links driven message by message, to stop wherever a test needs
class Links {
    private:
        x::net::Loop _loop;
        x::security::Context _context = x::security::Context::client();
        std::vector<std::shared_ptr<x::net::WebSocket>> _sockets;
        std::vector<std::shared_ptr<Inbox>> _inboxes;

    public:
        // Opens one more link and returns its index, throws when it cannot
        std::size_t open(const xmesh::compute::Target& target)
        {
            const std::shared_ptr<Inbox> inbox = std::make_shared<Inbox>();
            const std::shared_ptr<std::promise<std::shared_ptr<x::net::WebSocket>>> opened
                = std::make_shared<std::promise<std::shared_ptr<x::net::WebSocket>>>();
            std::future<std::shared_ptr<x::net::WebSocket>> socket = opened->get_future();
            x::net::ConnectOptions options;

            options.host = target.host;
            options.port = target.port;
            options.path = "/link";
            options.pin = x::security::from_hex(target.fingerprint).value_or(x::security::Bytes{});
            this->_loop.invoke([this, &options, inbox, opened]() {
                x::net::connect_websocket(this->_loop, options, this->_context,
                    [inbox, opened](std::shared_ptr<x::net::WebSocket> connected) {
                        connected->onText([inbox](std::string_view data) {
                            std::lock_guard lock(inbox->lock);

                            inbox->messages.push_back(x::app::Value::parse(data));
                        });
                        connected->onClose([inbox]() {
                            std::lock_guard lock(inbox->lock);

                            inbox->closed = true;
                        });
                        opened->set_value(std::move(connected));
                    },
                    [opened](const std::string&) {opened->set_value(nullptr);});
            });
            if (socket.wait_for(20s) != std::future_status::ready) throw utils::exception::ErrorException(utils::exception::InternalCode::SocketInit, "no answer");
            this->_sockets.push_back(socket.get());
            if (!this->_sockets.back()) throw utils::exception::ErrorException(utils::exception::InternalCode::SocketInit, "not opened");
            this->_inboxes.push_back(inbox);
            return this->_sockets.size() - 1;
        };

        void send(const std::size_t link, const x::app::Value& message)
        {
            this->_loop.invoke([this, link, &message]() {this->_sockets[link]->sendText(message.dump());});
        };

        // The first message of this type, nullopt after the delay
        std::optional<x::app::Value> wait(const std::size_t link, const std::string& type, const std::chrono::milliseconds delay = 10s)
        {
            const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + delay;

            do {
                {
                    std::lock_guard lock(this->_inboxes[link]->lock);

                    for (const x::app::Value& message: this->_inboxes[link]->messages)
                        if (message.value("t", "") == type) return message;
                }
                std::this_thread::sleep_for(10ms);
            } while (std::chrono::steady_clock::now() < end);
            return std::nullopt;
        };

        std::size_t closed(void)
        {
            std::size_t count = 0;

            for (const std::shared_ptr<Inbox>& inbox: this->_inboxes) {
                std::lock_guard lock(inbox->lock);

                if (inbox->closed) ++count;
            }
            return count;
        };

        // False when fewer links are closed after the delay
        bool closedAtLeast(const std::size_t count, const std::chrono::milliseconds delay)
        {
            const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + delay;

            while (this->closed() < count) {
                if (std::chrono::steady_clock::now() >= end) return false;
                std::this_thread::sleep_for(10ms);
            }
            return true;
        };

        Links(void)
        {
            this->_loop.start();
        };
        Links(const Links&) = delete;
        Links& operator=(const Links&) = delete;

        ~Links() {this->_loop.stop();};
};

// A node of its own: temporary folder, loopback, any free port
static xmesh::compute::NodeOptions local_options(const std::filesystem::path& folder)
{
    xmesh::compute::NodeOptions options;

    options.folder = folder;
    options.address = "127.0.0.1";
    options.port = 0;
    options.confirm = false;
    return options;
}

static std::filesystem::path no_build(xmesh::compute::QueuedJob&, const std::filesystem::path&,
    const xmesh::compute::Progress&, const std::stop_token&)
{
    return {};
}

static x::net::Response no_page(const x::net::Request&)
{
    return x::net::Response::error(404);
}

/* ------------------------------- Node ------------------------------- */
TEST(Node, RoomForOneMoreLink) {
    std::vector<xmesh::compute::UnpairedLink> links = {{"192.0.2.9", 1}, {"192.0.2.7", 3}, {"192.0.2.7", 2}};

    EXPECT_EQ(xmesh::compute::link_to_close(links, "192.0.2.7", 16, 4), std::nullopt);
    // The oldest of the address, then the oldest of all
    EXPECT_EQ(xmesh::compute::link_to_close(links, "192.0.2.7", 16, 2), std::optional<std::size_t>{2});
    EXPECT_EQ(xmesh::compute::link_to_close(links, "192.0.2.8", 3, 2), std::optional<std::size_t>{0});
    // A loopback address has no count of its own
    for (const char* loopback: {"127.0.0.1", "::1"}) {
        links = {{loopback, 2}, {loopback, 1}, {loopback, 3}};
        EXPECT_EQ(xmesh::compute::link_to_close(links, loopback, 16, 2), std::nullopt);
        EXPECT_EQ(xmesh::compute::link_to_close(links, loopback, 3, 2), std::optional<std::size_t>{1});
    }
}

TEST(Node, JobOfAnUnknownDeviceIsNotRun) {
    tests::tools::TempDir folder;
    xmesh::compute::Node node(local_options(folder / "node"), no_build);
    const std::filesystem::path capture = folder / "capture.xcap";

    tests::tools::put(capture, "capture");

    const xmesh::compute::QueuedJob job = node.queue().submit("gone", "a", capture);

    node.start(no_page);
    ASSERT_NE(node.queue().find(job.id), std::nullopt);
    EXPECT_EQ(node.queue().find(job.id)->state, xmesh::compute::QueueState::Cancelled);
}

TEST(Node, PairsWhileOtherLinksWait) {
    tests::tools::TempDir folder;
    xmesh::compute::NodeOptions options = local_options(folder / "node");

    options.pairing = 8s;
    options.unpaired = 4;

    xmesh::compute::Node node(options, no_build);

    node.start(no_page);

    const std::optional<xmesh::compute::Target> target = xmesh::compute::parse_target(node.link("127.0.0.1"));

    ASSERT_TRUE(target);

    Links silent;

    for (std::size_t i = 0; i < 3 * options.unpaired; ++i) (void)silent.open(*target);
    // Only the newest ones are kept
    EXPECT_TRUE(silent.closedAtLeast(2 * options.unpaired, 5s));

    xmesh::compute::Client client(folder / "known.json", "test");

    client.connect(*target);
    EXPECT_TRUE(client.jobs().is_array());
    // The others are closed by the delay, the paired one stays
    EXPECT_TRUE(silent.closedAtLeast(3 * options.unpaired, 20s));
    std::this_thread::sleep_for(options.pairing);
    EXPECT_TRUE(client.jobs().is_array());
}

TEST(Node, LinkFollowsTheDeviceList) {
    tests::tools::TempDir folder;
    xmesh::compute::Node node(local_options(folder / "node"), no_build);

    node.start(no_page);

    const std::optional<xmesh::compute::Target> target = xmesh::compute::parse_target(node.link("127.0.0.1"));

    ASSERT_TRUE(target);

    Links links;
    const std::size_t link = links.open(*target);
    x::security::ClientAuth auth(xmesh::compute::APP, x::security::from_hex(target->fingerprint).value_or(x::security::Bytes{}));

    links.send(link, {{"t", "hello"}, {"device", ""}, {"name", "test"}, {"kind", "tty"}, {"os", "desktop"},
        {"nonce", x::security::to_hex(auth.nonce())}});

    const std::optional<x::app::Value> challenge = links.wait(link, "challenge");

    ASSERT_TRUE(challenge);

    std::optional<x::app::Value> answer = auth.answer(*challenge, target->code, "", true);

    ASSERT_TRUE(answer);
    (*answer)["t"] = "auth";
    links.send(link, *answer);
    ASSERT_TRUE(links.wait(link, "welcome"));

    // As `xmesh devices untrust`, from another process
    x::security::DeviceRegistry other(folder / "node");

    other.load();
    ASSERT_EQ(other.devices().size(), 1u);
    other.setTrusted(other.devices().front().id, false);

    // Nothing is sent: the node closes by itself
    const std::optional<x::app::Value> error = links.wait(link, "error");

    ASSERT_TRUE(error);
    EXPECT_EQ(error->value("message", ""), "this device was revoked");
    EXPECT_TRUE(links.closedAtLeast(1, 10s));
}

/* ------------------------------ Client ------------------------------ */
// The node goes away in the middle of an upload: the client connects again and every byte arrives
TEST(Client, UploadCutInTheMiddleArrivesWhole) {
    tests::tools::TempDir folder;
    xmesh::compute::NodeOptions options = local_options(folder / "node");
    std::unique_ptr<xmesh::compute::Node> node = std::make_unique<xmesh::compute::Node>(options, no_build);

    node->start(no_page);
    options.port = node->port();

    const std::optional<xmesh::compute::Target> target = xmesh::compute::parse_target(node->link("127.0.0.1"));
    const std::filesystem::path capture = folder / "capture.xcap";
    std::string content(3 * xmesh::compute::CHUNK + 5, '\0');

    ASSERT_TRUE(target);
    for (std::size_t i = 0; i < content.size(); ++i) content[i] = static_cast<char>(i * 31 + i / 251);
    tests::tools::put(capture, content);

    xmesh::compute::Client client(folder / "known.json", "test");
    std::size_t lost = 0;
    bool cut = false;

    client.setLost([&lost](const std::chrono::seconds) {++lost;});
    client.connect(*target);

    const std::string id = client.submit(capture, [&](const std::uint64_t, const std::uint64_t) {
        if (cut) return;
        cut = true;
        node.reset();
        node = std::make_unique<xmesh::compute::Node>(options, no_build);
        node->start(no_page);
    });

    EXPECT_TRUE(cut);
    EXPECT_GE(lost, 1u);
    EXPECT_EQ(x::security::to_hex(x::security::sha256_file(node->queue().captureFile(id))),
        x::security::to_hex(x::security::sha256_file(capture)));
    EXPECT_EQ(client.jobs().size(), 1u);
}

TEST(Client, ConnectsAgainForTheNextCall) {
    tests::tools::TempDir folder;
    xmesh::compute::NodeOptions options = local_options(folder / "node");
    std::unique_ptr<xmesh::compute::Node> node = std::make_unique<xmesh::compute::Node>(options, no_build);

    node->start(no_page);
    options.port = node->port();

    const std::optional<xmesh::compute::Target> target = xmesh::compute::parse_target(node->link("127.0.0.1"));
    const std::filesystem::path capture = folder / "capture.xcap";

    ASSERT_TRUE(target);
    tests::tools::put(capture, "\xc3\xa9 \xe2\x82\xac \xf0\x9f\x98\x80");

    xmesh::compute::Client client(folder / "known.json", "test");

    client.connect(*target);
    node.reset();
    node = std::make_unique<xmesh::compute::Node>(options, no_build);
    node->start(no_page);

    const std::string id = client.submit(capture);

    EXPECT_EQ(x::security::to_hex(x::security::sha256_file(node->queue().captureFile(id))),
        x::security::to_hex(x::security::sha256_file(capture)));
}
