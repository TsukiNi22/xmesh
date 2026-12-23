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
##  @file UploadStore.cpp

File Description:
##  Unit tests of the UploadStore & safe_label
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "xmesh/core/compute/UploadStore.hpp"
#include "xmesh/core/compute/protocol.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/security/crypto/hash.hpp"
#include "tools/TempDir.hpp"
#include "tools/errors.hpp"
#include <gtest/gtest.h>
#include <chrono>
#include <string>

/* ------------------------------ Fixture ----------------------------- */
class UploadStoreTest: public ::testing::Test {
    protected:
        tests::tools::TempDir _folder;
        xmesh::compute::UploadStore _store{_folder / "uploads"};

        static std::string digest_(const std::string& data) {return x::security::to_hex(x::security::sha256(data));};
};

/* ---------------------------- UploadStore --------------------------- */
TEST_F(UploadStoreTest, PiecesThenTheFile) {
    const xmesh::compute::Upload upload = this->_store.begin("phone", "cup", 6, digest_("abcdef"));

    EXPECT_EQ(upload.received, 0U);
    EXPECT_EQ(this->_store.write(upload.id, "phone", 0, "abc"), 3U);
    EXPECT_EQ(this->_store.write(upload.id, "phone", 3, "def"), 6U);
    EXPECT_EQ(this->_store.finish(upload.id, "phone", this->_folder / "cup.xcap").name, "cup");
    EXPECT_EQ(tests::tools::content(this->_folder / "cup.xcap"), "abcdef");
    EXPECT_EQ(this->_store.find(upload.id, "phone"), std::nullopt);
}

TEST_F(UploadStoreTest, ResumedWhereItStopped) {
    const xmesh::compute::Upload upload = this->_store.begin("phone", "cup", 6, digest_("abcdef"));

    (void)this->_store.write(upload.id, "phone", 0, "abc");

    const xmesh::compute::Upload again = this->_store.begin("phone", "cup", 6, digest_("abcdef"));

    EXPECT_EQ(again.id, upload.id);
    EXPECT_EQ(again.received, 3U);
}

TEST_F(UploadStoreTest, Refusals) {
    const utils::exception::InternalCode refused = utils::exception::InternalCode::InvalidArgument;
    const xmesh::compute::Upload upload = this->_store.begin("phone", "cup", 4);

    EXPECT_EQ(tests::tools::code_of([&] {(void)this->_store.begin("phone", "cup", 0);}), refused);
    EXPECT_EQ(tests::tools::code_of([&] {(void)this->_store.begin("phone", "cup", xmesh::compute::MAX_CAPTURE + 1);}), refused);
    EXPECT_EQ(tests::tools::code_of([&] {(void)this->_store.begin("phone", "cup", 4, "zz");}), refused);
    EXPECT_EQ(tests::tools::code_of([&] {(void)this->_store.write(upload.id, "phone", 1, "a");}), refused);
    EXPECT_EQ(tests::tools::code_of([&] {(void)this->_store.write(upload.id, "phone", 0, "abcde");}), refused);
    EXPECT_EQ(tests::tools::code_of([&] {(void)this->_store.write(upload.id, "tablet", 0, "a");}), refused);
    EXPECT_EQ(tests::tools::code_of([&] {(void)this->_store.write("../../x", "phone", 0, "a");}), refused);
    EXPECT_EQ(tests::tools::code_of([&] {(void)this->_store.finish(upload.id, "phone", this->_folder / "cup.xcap");}), refused);
    EXPECT_EQ(this->_store.find(upload.id, "tablet"), std::nullopt);
}

TEST_F(UploadStoreTest, WrongDigestRemovesTheUpload) {
    const xmesh::compute::Upload upload = this->_store.begin("phone", "cup", 3, digest_("abc"));

    (void)this->_store.write(upload.id, "phone", 0, "abd");
    EXPECT_EQ(tests::tools::code_of([&] {(void)this->_store.finish(upload.id, "phone", this->_folder / "cup.xcap");}),
        utils::exception::InternalCode::Codec);
    EXPECT_EQ(this->_store.find(upload.id, "phone"), std::nullopt);
    EXPECT_FALSE(std::filesystem::exists(this->_folder / "cup.xcap"));
}

TEST_F(UploadStoreTest, UnfinishedOnesAreLimited) {
    for (std::size_t i = 0; i < xmesh::compute::MAX_UNFINISHED; ++i)
        (void)this->_store.begin("phone", "cup", 4);
    EXPECT_EQ(tests::tools::code_of([&] {(void)this->_store.begin("phone", "cup", 4);}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(this->_store.begin("tablet", "cup", 4).received, 0U);
}

TEST_F(UploadStoreTest, RemovedAndPruned) {
    const xmesh::compute::Upload first = this->_store.begin("phone", "a", 4);
    const xmesh::compute::Upload second = this->_store.begin("phone", "b", 4);

    this->_store.remove(first.id, "phone");
    EXPECT_EQ(this->_store.find(first.id, "phone"), std::nullopt);
    this->_store.prune(std::chrono::hours(1));
    EXPECT_NE(this->_store.find(second.id, "phone"), std::nullopt);
    this->_store.prune(std::chrono::hours(0));
    EXPECT_EQ(this->_store.find(second.id, "phone"), std::nullopt);
}

/* ---------------------------- safe_label ---------------------------- */
TEST(SafeLabel, KeepsNoPath) {
    EXPECT_EQ(xmesh::compute::safe_label("cup_2.v1"), "cup_2.v1");
    EXPECT_EQ(xmesh::compute::safe_label("my cup"), "my-cup");
    EXPECT_EQ(xmesh::compute::safe_label("../../etc/passwd"), "etc-passwd");
    EXPECT_EQ(xmesh::compute::safe_label("..."), "scan");
    EXPECT_EQ(xmesh::compute::safe_label(""), "scan");
    EXPECT_EQ(xmesh::compute::safe_label(std::string(200, 'a')).size(), 48U);
}
