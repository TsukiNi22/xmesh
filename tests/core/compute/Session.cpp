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
##  @file Session.cpp

File Description:
##  Unit tests of the Session: pairing, upload, jobs and download, without transport
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/security/pairing/PairingCode.hpp"
#include "x/security/pairing/ClientAuth.hpp"
#include "xmesh/core/compute/protocol.hpp"
#include "xmesh/core/compute/Session.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/security/crypto/hash.hpp"
#include "tools/TempDir.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <optional>
#include <chrono>
#include <string>
#include <vector>

/* ------------------------------ Fixture ----------------------------- */
class SessionTest: public ::testing::Test {
    protected:
        tests::tools::TempDir _folder;
        x::security::PairingCode _code{9, std::chrono::seconds(300), x::security::Argon2Cost{1024, 1, 1}};
        x::security::DeviceRegistry _registry{_folder / "devices"};
        x::security::HostAuth _auth{xmesh::compute::APP, _code, _registry, x::security::Bytes(32, 'f')};
        xmesh::compute::UploadStore _uploads{_folder / "uploads"};
        xmesh::compute::Tokens _tokens;
        xmesh::compute::JobQueue _queue{_folder / "queue", [this](xmesh::compute::QueuedJob&, const std::filesystem::path&,
            const xmesh::compute::Progress&, const std::stop_token&) {
            const std::filesystem::path model = this->_folder / "model.tmp";

            tests::tools::put(model, "model");
            return model;
        }};
        std::vector<x::app::Value> _sent;
        std::string _binary;
        bool _closed = false;
        bool _asked = false;
        std::string _askedName;
        xmesh::compute::Session _session{
            {_auth, _registry, _uploads, _queue, _tokens, "node"},
            {
                [this](const std::string& text) {this->_sent.push_back(x::app::Value::parse(text));},
                [this](const std::string& data) {this->_binary += data;},
                [this] {this->_closed = true;},
                [this](const x::security::Device& device) {this->_asked = true; this->_askedName = device.name;},
            },
            "192.0.2.1",
        };

        // Another connection to the same node
        struct Visit {
            std::vector<x::app::Value> sent;
            bool asked = false;
            xmesh::compute::Session session;

            explicit Visit(xmesh::compute::Services services)
            : session{services,
                {
                    [this](const std::string& text) {this->sent.push_back(x::app::Value::parse(text));},
                    [](const std::string&) {},
                    [] {},
                    [this](const x::security::Device&) {this->asked = true;},
                },
                "192.0.2.1"}
            { /* Nothing */ };
            void say(const x::app::Value& message) {this->session.onText(message.dump());};
        };

        void SetUp(void) override
        {
            x::security::HostPolicy policy;

            policy.approval = x::security::Approval::Never;
            this->_auth.configure(policy);
        };

        void say_(const x::app::Value& message) {this->_session.onText(message.dump());};

        // The token of the welcome
        std::string token_(void) const
        {
            for (const x::app::Value& message: this->_sent)
                if (message.value("t", "") == "welcome") return message.value("token", "");
            return "";
        };

        // The last message of the node
        x::app::Value last_(void) const {return this->_sent.empty() ? x::app::Value::object() : this->_sent.back();};

        void hello_(void)
        {
            this->say_({{"t", "hello"}, {"device", ""}, {"name", "Phone"}, {"kind", "apk"}, {"os", "Android"},
                {"nonce", x::security::to_hex(x::security::HostAuth::nonce())}});
        };

        void auth_(const std::string& code) {this->say_({{"t", "auth"}, {"method", "code"}, {"code", code}, {"remember", false}});};

        void pair_(void)
        {
            this->hello_();
            this->auth_(this->_code.display());
        };
};

/* ------------------------------ Session ----------------------------- */
TEST_F(SessionTest, NothingBeforeTheAuthentication) {
    this->say_({{"t", "jobs"}});
    EXPECT_EQ(this->last_().value("t", ""), "error");
    EXPECT_TRUE(this->_closed);
    EXPECT_FALSE(this->_session.ready());
}

TEST_F(SessionTest, NoBinaryBeforeTheAuthentication) {
    this->_session.onBinary("data");
    EXPECT_TRUE(this->_closed);
}

TEST_F(SessionTest, MalformedMessage) {
    this->_session.onText("not json");
    EXPECT_EQ(this->last_().value("message", ""), "malformed message");
    EXPECT_TRUE(this->_closed);
}

TEST_F(SessionTest, PairedWithTheCode) {
    this->hello_();
    EXPECT_EQ(this->last_().value("host", ""), "node");
    this->auth_(this->_code.display());
    EXPECT_EQ(this->last_().value("t", ""), "welcome");
    EXPECT_TRUE(this->_session.ready());
    EXPECT_FALSE(this->_closed);

    const x::app::Value welcome = this->last_();

    ASSERT_TRUE(welcome.contains("device"));
    EXPECT_EQ(this->_tokens.device(welcome.value("token", "")), welcome["device"].value("id", ""));
}

TEST_F(SessionTest, WrongCode) {
    this->hello_();
    this->auth_("000-000-000");
    EXPECT_EQ(this->last_().value("t", ""), "error");
    EXPECT_TRUE(this->_closed);
    EXPECT_FALSE(this->_session.ready());
}

TEST_F(SessionTest, AcceptedOnTheNode) {
    this->_auth.configure({});
    this->pair_();
    EXPECT_EQ(this->last_().value("t", ""), "wait");
    EXPECT_TRUE(this->_asked);
    EXPECT_FALSE(this->_session.ready());
    this->_session.decide(xmesh::compute::Answer::Yes);
    EXPECT_EQ(this->last_().value("t", ""), "welcome");
    EXPECT_TRUE(this->_session.ready());
}

TEST_F(SessionTest, ANameCannotDriveTheTerminal) {
    this->_auth.configure({});
    this->say_({{"t", "hello"}, {"device", ""}, {"name", "Ph\x1b[2Jo\xc2\x9bne\r\n"}, {"kind", "apk"}, {"os", "Android"}, // xstyle: ignore LU-ANSI - test data: what a hostile client sends
        {"nonce", x::security::to_hex(x::security::HostAuth::nonce())}});
    this->auth_(this->_code.display());
    EXPECT_EQ(this->_askedName, "Ph[2Jone");
}

TEST_F(SessionTest, NoQuestionWithoutTheCode) {
    this->_auth.configure({});
    this->hello_();
    this->auth_("000-000-000");
    EXPECT_FALSE(this->_asked);
    EXPECT_TRUE(this->_closed);
}

TEST_F(SessionTest, RefusedOnTheNode) {
    this->_auth.configure({});
    this->pair_();
    this->_session.decide(xmesh::compute::Answer::No);
    EXPECT_EQ(this->last_().value("message", ""), "refused on the PC");
    EXPECT_TRUE(this->_closed);
    EXPECT_FALSE(this->_session.ready());
    EXPECT_TRUE(this->_registry.devices().empty());
}

TEST_F(SessionTest, RefusedWithoutAnAnswer) {
    this->_auth.configure({});
    this->pair_();
    this->_session.decide(xmesh::compute::Answer::Silent);
    EXPECT_EQ(this->last_().value("message", ""), xmesh::compute::refusal(xmesh::compute::Answer::Silent));
    EXPECT_TRUE(this->_closed);
    EXPECT_TRUE(this->_registry.devices().empty());
}

TEST_F(SessionTest, RefusedWithNoOneToAsk) {
    this->_auth.configure({});
    this->pair_();
    this->_session.decide(xmesh::compute::Answer::Nobody);
    EXPECT_EQ(this->last_().value("message", ""), xmesh::compute::refusal(xmesh::compute::Answer::Nobody));
    EXPECT_TRUE(this->_closed);
    EXPECT_TRUE(this->_registry.devices().empty());
}

TEST_F(SessionTest, AnAcceptedDeviceOpensWithItsSecretWithoutAQuestion) {
    x::security::ClientAuth first{xmesh::compute::APP, x::security::Bytes(32, 'f'), x::security::Argon2Cost{1024, 1, 1}};

    this->_auth.configure({});
    this->say_({{"t", "hello"}, {"device", ""}, {"name", "Phone"}, {"kind", "tty"}, {"os", "desktop"},
        {"nonce", x::security::to_hex(first.nonce())}});

    std::optional<x::app::Value> answer = first.answer(this->last_(), this->_code.display(), "", true);

    ASSERT_TRUE(answer);
    (*answer)["t"] = "auth";
    this->say_(*answer);
    this->_session.decide(xmesh::compute::Answer::Yes);

    const std::string device = this->last_().at("device").value("id", "");
    const std::string secret = this->last_().at("device").value("secret", "");

    ASSERT_TRUE(this->_registry.find(device));
    EXPECT_TRUE(this->_registry.find(device)->trusted);

    x::security::ClientAuth second{xmesh::compute::APP, x::security::Bytes(32, 'f')};
    Visit again{{this->_auth, this->_registry, this->_uploads, this->_queue, this->_tokens, "node"}};

    again.say({{"t", "hello"}, {"device", device}, {"name", "Phone"}, {"kind", "tty"}, {"os", "desktop"},
        {"nonce", x::security::to_hex(second.nonce())}});
    answer = second.answer(again.sent.back(), "", secret, false);
    ASSERT_TRUE(answer);
    (*answer)["t"] = "auth";
    again.say(*answer);
    EXPECT_TRUE(again.session.ready());
    EXPECT_FALSE(again.asked);

    // A typed code is asked again, whoever types it
    Visit typed{{this->_auth, this->_registry, this->_uploads, this->_queue, this->_tokens, "node"}};

    typed.say({{"t", "hello"}, {"device", device}, {"name", "Phone"}, {"kind", "web"}, {"os", "Android"},
        {"nonce", x::security::to_hex(x::security::HostAuth::nonce())}});
    typed.say({{"t", "auth"}, {"method", "code"}, {"code", this->_code.display()}, {"remember", false}});
    EXPECT_TRUE(typed.asked);
    EXPECT_FALSE(typed.session.ready());
}

// --no-confirm: the policy of the fixture
TEST_F(SessionTest, TheCodeAloneWithoutTheApproval) {
    this->pair_();
    EXPECT_TRUE(this->_session.ready());
    EXPECT_FALSE(this->_asked);
}

TEST_F(SessionTest, UploadBuildAndDownload) {
    this->pair_();
    this->say_({{"t", "upload"}, {"name", "cup"}, {"size", 6}});

    const std::string upload = this->last_().value("id", "");

    EXPECT_EQ(this->last_().value("offset", 99), 0);
    this->_session.onBinary("abc");
    EXPECT_EQ(this->last_().value("offset", 0), 3);
    this->_session.onBinary("def");
    this->say_({{"t", "submit"}, {"id", upload}});
    ASSERT_EQ(this->last_().value("t", ""), "submitted");

    const std::string job = this->last_()["job"].value("id", "");

    this->say_({{"t", "download"}, {"id", job}});
    EXPECT_EQ(this->last_().value("request", ""), "download");
    EXPECT_FALSE(this->_closed);
    EXPECT_TRUE(this->_queue.step());
    this->say_({{"t", "jobs"}});
    EXPECT_EQ(this->last_()["jobs"][0].value("state", ""), "done");
    this->say_({{"t", "download"}, {"id", job}});
    EXPECT_EQ(this->last_().value("size", 0), 5);
    EXPECT_EQ(this->_binary, "model");
    this->say_({{"t", "download"}, {"id", job}, {"offset", 100}});
    EXPECT_EQ(this->last_().value("t", ""), "error");
    this->say_({{"t", "remove"}, {"id", job}});
    EXPECT_EQ(this->last_().value("t", ""), "removed");
    EXPECT_TRUE(this->_queue.jobs().empty());
}

TEST_F(SessionTest, UploadRemovedWhenTheConnectionIsGone) {
    this->pair_();
    this->say_({{"t", "upload"}, {"name", "cup"}, {"size", 6}});

    const std::string upload = this->last_().value("id", "");
    const std::string device = this->_tokens.device(this->token_()).value_or("");

    this->_session.onBinary("abc");
    this->_session.closed();
    EXPECT_EQ(this->_uploads.find(upload, device), std::nullopt);
    EXPECT_FALSE(this->_session.ready());
}

TEST_F(SessionTest, UploadWithADigestGoesOnAfterACut) {
    const std::string digest = x::security::to_hex(x::security::sha256("abcdef"));

    this->pair_();

    const std::string token = this->token_();
    const std::string device = this->_tokens.device(token).value_or("");

    this->say_({{"t", "upload"}, {"name", "cup"}, {"size", 6}, {"sha256", digest}});

    const std::string upload = this->last_().value("id", "");

    this->_session.onBinary("abc");
    this->_session.closed();

    const std::optional<xmesh::compute::Upload> kept = this->_uploads.find(upload, device);

    ASSERT_TRUE(kept);
    EXPECT_EQ(kept->received, 3U);
}

TEST_F(SessionTest, SubmittedTwiceGivesOneJob) {
    this->pair_();
    this->say_({{"t", "upload"}, {"name", "cup"}, {"size", 3}});

    const std::string upload = this->last_().value("id", "");

    this->_session.onBinary("abc");
    this->say_({{"t", "submit"}, {"id", upload}});

    const std::string job = this->last_()["job"].value("id", "");

    this->say_({{"t", "submit"}, {"id", upload}});
    EXPECT_EQ(this->last_().value("t", ""), "submitted");
    EXPECT_EQ(this->last_()["job"].value("id", ""), job);
    EXPECT_EQ(this->_queue.jobs().size(), 1U);
}

TEST_F(SessionTest, ALongNameIsCutBetweenTwoCharacters) {
    const std::string start(63, 'a');

    this->_auth.configure({});
    this->say_({{"t", "hello"}, {"device", ""}, {"name", start + "\xc3\xa9 and more"}, {"kind", "apk"}, {"os", "Android"},
        {"nonce", x::security::to_hex(x::security::HostAuth::nonce())}});
    this->auth_(this->_code.display());
    EXPECT_EQ(this->_askedName, start);
}

TEST_F(SessionTest, AnotherUploadRemovesThePrevious) {
    this->pair_();

    const std::string device = this->_tokens.device(this->token_()).value_or("");

    this->say_({{"t", "upload"}, {"name", "cup"}, {"size", 6}});

    const std::string first = this->last_().value("id", "");

    this->say_({{"t", "upload"}, {"name", "mug"}, {"size", 3}});

    const std::string second = this->last_().value("id", "");

    EXPECT_EQ(this->_uploads.find(first, device), std::nullopt);
    EXPECT_NE(this->_uploads.find(second, device), std::nullopt);
}

TEST_F(SessionTest, TooManyBytesRemoveTheUpload) {
    this->pair_();

    const std::string device = this->_tokens.device(this->token_()).value_or("");

    this->say_({{"t", "upload"}, {"name", "cup"}, {"size", 2}});

    const std::string upload = this->last_().value("id", "");

    this->_session.onBinary("abc");
    EXPECT_EQ(this->last_().value("t", ""), "error");
    EXPECT_EQ(this->_uploads.find(upload, device), std::nullopt);
    EXPECT_FALSE(this->_closed);
}

TEST_F(SessionTest, NothingReadAfterAFailure) {
    this->pair_();
    this->say_({{"t", "upload"}, {"name", "cup"}, {"size", 6}});
    this->_session.onText("not json");

    const std::size_t sent = this->_sent.size();

    this->say_({{"t", "jobs"}});
    this->_session.onBinary("abc");
    EXPECT_EQ(this->_sent.size(), sent);
    EXPECT_TRUE(std::filesystem::is_empty(this->_folder / "uploads"));
}

TEST_F(SessionTest, RefusedRequestKeepsTheLink) {
    this->pair_();
    this->say_({{"t", "nope"}});
    EXPECT_EQ(this->last_().value("request", ""), "nope");
    this->_session.onBinary("data");
    EXPECT_EQ(this->last_().value("request", ""), "upload");
    EXPECT_FALSE(this->_closed);
}

TEST_F(SessionTest, RevokedDevice) {
    this->pair_();
    ASSERT_TRUE(this->last_().contains("device"));
    this->_registry.ban(this->last_()["device"].value("id", ""), "test");
    this->say_({{"t", "jobs"}});
    EXPECT_EQ(this->last_().value("message", ""), "this device was revoked");
    EXPECT_TRUE(this->_closed);
}

TEST_F(SessionTest, PushedJobsOfThisDeviceOnly) {
    this->pair_();

    const std::string device = this->_tokens.device(this->last_().value("token", "")).value_or("");
    const std::size_t sent = this->_sent.size();
    xmesh::compute::QueuedJob job;

    job.owner = "another";
    this->_session.push(job);
    EXPECT_EQ(this->_sent.size(), sent);
    job.owner = device;
    this->_session.push(job);
    EXPECT_EQ(this->last_().value("t", ""), "job");
}
