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
##  Unit tests of the HttpApi
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/security/pairing/PairingCode.hpp"
#include "xmesh/core/compute/protocol.hpp"
#include "xmesh/core/compute/HttpApi.hpp"
#include "tools/TempDir.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <algorithm>
#include <utility>
#include <chrono>
#include <string>

/* ------------------------------- Tools ------------------------------ */
// What the server sends of a file answer
static std::string sent(const x::net::Response& response)
{
    return tests::tools::content(response.file).substr(response.offset, response.length);
}

/* ------------------------------ Fixture ----------------------------- */
class HttpApiTest: public ::testing::Test {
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
        xmesh::compute::HttpApi _api{xmesh::compute::Services{_auth, _registry, _uploads, _queue, _tokens, "node"}};
        std::string _token;

        void SetUp(void) override
        {
            x::security::Device device;

            device.id = "phone";
            this->_registry.upsert(device);
            this->_token = this->_tokens.issue("phone");
        };

        x::net::Response call_(const std::string& method, const std::string& path, const std::string& body = "",
            const std::string& query = "")
        {
            x::net::Request request;

            request.method = method;
            request.path = path;
            request.query = query;
            request.body = body;
            if (!this->_token.empty()) request.headers["authorization"] = "Bearer " + this->_token;
            return this->_api.handle(request);
        };

        // The "id" of the upload made of `data`
        std::string upload_(const std::string& data)
        {
            const x::net::Response begun = this->call_("POST", "/api/upload",
                x::app::Value{{"name", "cup"}, {"size", data.size()}}.dump());
            const std::string id = x::app::Value::parse(begun.body).value("id", "");

            (void)this->call_("POST", "/api/upload/" + id, data, "offset=0");
            return id;
        };
};

/* ------------------------------ HttpApi ----------------------------- */
TEST_F(HttpApiTest, TokenNeeded) {
    this->_token.clear();
    EXPECT_EQ(this->call_("GET", "/api/jobs").status, 401);
    this->_token = "wrong";
    EXPECT_EQ(this->call_("GET", "/api/jobs").status, 401);
}

TEST_F(HttpApiTest, BannedDevice) {
    this->_registry.ban("phone", "test");
    EXPECT_EQ(this->call_("GET", "/api/jobs").status, 401);
}

TEST_F(HttpApiTest, UploadBuildAndResult) {
    const std::string upload = this->upload_("abcdef");
    const x::net::Response finished = this->call_("POST", "/api/finish/" + upload);

    ASSERT_EQ(finished.status, 200);

    const std::string job = x::app::Value::parse(finished.body)["job"].value("id", "");

    EXPECT_EQ(this->call_("GET", "/api/result/" + job).status, 400);
    EXPECT_TRUE(this->_queue.step());

    const x::net::Response result = this->call_("GET", "/api/result/" + job);

    EXPECT_EQ(result.status, 200);
    EXPECT_EQ(result.type, "model/gltf-binary");
    EXPECT_EQ(sent(result), "model");
    EXPECT_EQ(x::app::Value::parse(this->call_("GET", "/api/jobs").body)["jobs"].size(), 1U);

    // The rest of the model, then its end
    const x::net::Response rest = this->call_("GET", "/api/result/" + job, "", "offset=2");
    const std::pair<std::string, std::string> whole{"X-File-Size", "5"};

    EXPECT_EQ(sent(rest), "del");
    EXPECT_NE(std::find(rest.headers.begin(), rest.headers.end(), whole), rest.headers.end());
    EXPECT_EQ(sent(this->call_("GET", "/api/result/" + job, "", "offset=5")), "");
    EXPECT_EQ(this->call_("GET", "/api/result/" + job, "", "offset=6").status, 400);
    EXPECT_EQ(this->call_("GET", "/api/result/" + job, "", "offset=x").status, 400);
    EXPECT_EQ(this->call_("GET", "/api/log/" + job, "", "offset=-1").status, 400);
}

TEST_F(HttpApiTest, ModelSentByPieces) {
    const std::filesystem::path large = this->_folder / "large";

    tests::tools::put(large, std::string(xmesh::compute::CHUNK + 3, 'm'));

    xmesh::compute::JobQueue queue{this->_folder / "big", [&large](xmesh::compute::QueuedJob&, const std::filesystem::path&,
        const xmesh::compute::Progress&, const std::stop_token&) {return large;}};
    xmesh::compute::HttpApi api{xmesh::compute::Services{this->_auth, this->_registry, this->_uploads, queue,
        this->_tokens, "node"}};
    x::net::Request request;

    tests::tools::put(this->_folder / "capture.xcap", "capture");

    const std::string job = queue.submit("phone", "cup", this->_folder / "capture.xcap").id;

    EXPECT_TRUE(queue.step());
    request.method = "GET";
    request.path = "/api/result/" + job;
    request.headers["authorization"] = "Bearer " + this->_token;
    EXPECT_EQ(api.handle(request).length, xmesh::compute::CHUNK);
    request.query = "offset=" + std::to_string(xmesh::compute::CHUNK);
    EXPECT_EQ(sent(api.handle(request)), "mmm");
}

// The answer of a piece was lost: the client learns where to go on, and nothing is written twice
TEST_F(HttpApiTest, PieceSentTwice) {
    const x::net::Response begun = this->call_("POST", "/api/upload", R"({"name":"cup","size":6})");
    const std::string id = x::app::Value::parse(begun.body).value("id", "");

    EXPECT_EQ(this->call_("POST", "/api/upload/" + id, "abc", "offset=0").status, 200);

    const x::net::Response again = this->call_("POST", "/api/upload/" + id, "abc", "offset=0");

    EXPECT_EQ(again.status, 409);
    EXPECT_EQ(x::app::Value::parse(again.body).value("offset", 0), 3);
    EXPECT_EQ(this->call_("POST", "/api/upload/" + id, "def", "offset=3").status, 200);
    EXPECT_EQ(this->call_("POST", "/api/finish/" + id).status, 200);
}

// The answer of the finish was lost: asked again, the same job and no second one
TEST_F(HttpApiTest, FinishedTwiceGivesOneJob) {
    const std::string upload = this->upload_("abcdef");
    const x::net::Response first = this->call_("POST", "/api/finish/" + upload);
    const x::net::Response second = this->call_("POST", "/api/finish/" + upload);

    ASSERT_EQ(first.status, 200);
    ASSERT_EQ(second.status, 200);
    EXPECT_EQ(x::app::Value::parse(second.body)["job"].value("id", ""), x::app::Value::parse(first.body)["job"].value("id", ""));
    EXPECT_EQ(this->_queue.jobs().size(), 1U);

    // Also after a restart of the node
    xmesh::compute::JobQueue again{this->_folder / "queue", [](xmesh::compute::QueuedJob&, const std::filesystem::path&,
        const xmesh::compute::Progress&, const std::stop_token&) {return std::filesystem::path{};}};

    ASSERT_EQ(again.jobs().size(), 1U);
    EXPECT_EQ(again.jobs()[0].upload, upload);
}

TEST_F(HttpApiTest, Refusals) {
    EXPECT_EQ(this->call_("GET", "/api/none").status, 404);
    EXPECT_EQ(this->call_("POST", "/api/jobs").status, 404);
    EXPECT_EQ(this->call_("POST", "/api/upload", "not json").status, 400);
    EXPECT_EQ(this->call_("POST", "/api/upload", R"({"name":"cup","size":0})").status, 400);
    EXPECT_EQ(this->call_("POST", "/api/upload/abcd", "data").status, 400);
    EXPECT_EQ(this->call_("POST", "/api/finish/abcd").status, 400);
    EXPECT_EQ(this->call_("POST", "/api/cancel/abcd").status, 400);
    EXPECT_EQ(this->call_("GET", "/api/log/abcd").status, 400);
}
