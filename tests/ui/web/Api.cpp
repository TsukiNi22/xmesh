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
##  @file Api.cpp

File Description:
##  Unit tests of the requests of the web viewer, without any server
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/project/Context.hpp"
#include "xmesh/core/project/Project.hpp"
#include "xmesh/ui/web/Api.hpp"
#include "tools/TempDir.hpp"
#include "tools/meshes.hpp"
#include <gtest/gtest.h>
#include <string>

/* ------------------------------ Fixture ----------------------------- */
class ApiTest: public ::testing::Test {
    protected:
        tests::tools::TempDir _root;
        xmesh::project::Context _context;

        void SetUp(void) override
        {
            this->_context.settings.projects = this->_root.path().string();
            (void)xmesh::project::create_project(this->_root.path(), "cup", xmesh::capture::Mode::Object);
        };

        x::net::Response send_(const std::string& method, const std::string& path, const std::string& query = "", const std::string& body = "")
        {
            xmesh::ui::Api api(this->_context);
            x::net::Request request;

            request.method = method;
            request.path = path;
            request.query = query;
            request.body = body;
            return api.handle(request);
        };

        void build_(void)
        {
            xmesh::project::open_project(this->_root.path(), "cup").saveModel(tests::tools::cube());
        };
};

/* -------------------------------- Api ------------------------------- */
TEST_F(ApiTest, ListsAndShows) {
    EXPECT_NE(this->send_("GET", "/api/projects").body.find("\"cup\""), std::string::npos);
    EXPECT_EQ(this->send_("GET", "/api/project", "name=cup").status, 200);
    EXPECT_EQ(this->send_("GET", "/api/nothing").status, 404);
}

TEST_F(ApiTest, UnknownProjectIsRefused) {
    EXPECT_EQ(this->send_("GET", "/api/project", "name=none").status, 400);
    EXPECT_EQ(this->send_("GET", "/api/project", "name=..%2F..").status, 400);
}

TEST_F(ApiTest, ModelOnceBuilt) {
    EXPECT_EQ(this->send_("GET", "/api/model", "name=cup").status, 404);
    this->build_();

    const x::net::Response response = this->send_("GET", "/api/model", "name=cup");

    EXPECT_EQ(response.status, 200);
    EXPECT_EQ(response.type, "model/gltf-binary");
    EXPECT_TRUE(response.body.starts_with("glTF"));
}

TEST_F(ApiTest, ScaleFromAMeasure) {
    this->build_();
    EXPECT_EQ(this->send_("POST", "/api/scale", "name=cup", R"({"segments":[{"a":[0,0,0],"b":[1,0,0],"length":0.1}]})").status, 200);
    EXPECT_EQ(xmesh::project::open_project(this->_root.path(), "cup").estimate().source, xmesh::scale::Source::Distance);
    EXPECT_EQ(this->send_("POST", "/api/scale", "name=cup", "not json").status, 400);
}

TEST_F(ApiTest, MeasuresPointsAndTheModel) {
    EXPECT_EQ(this->send_("GET", "/api/measure", "name=cup").status, 404);

    const x::net::Response points = this->send_("POST", "/api/measure", "name=cup", R"({"points":[[0,0,0],[1,0,0],[1,0,1]]})");

    EXPECT_EQ(points.status, 200);
    EXPECT_NE(points.body.find("\"area\""), std::string::npos);
    EXPECT_EQ(this->send_("POST", "/api/measure", "name=cup", R"({"points":[[0,0,0]]})").status, 400);

    this->build_();
    EXPECT_NE(this->send_("GET", "/api/measure", "name=cup").body.find("\"surface\""), std::string::npos);
}
