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
#include <filesystem>
#include <chrono>
#include <string>
#include <cctype>

/* ------------------------------ Fixture ----------------------------- */
class UploadStoreTest: public ::testing::Test {
    protected:
        tests::tools::TempDir _folder;
        xmesh::compute::UploadStore _store{_folder / "uploads"};

        static std::string digest_(const std::string& data) {return x::security::to_hex(x::security::sha256(data));};

        std::filesystem::path part_(const std::string& id) const {return this->_folder / ("uploads/" + id + ".part");};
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
    EXPECT_GT(again.claim, upload.claim);
}

TEST_F(UploadStoreTest, DigestFedByEachPiece) {
    std::string expected = digest_("abcdef");

    for (char& c: expected)
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));

    const xmesh::compute::Upload upload = this->_store.begin("phone", "cup", 6, expected);

    EXPECT_EQ(upload.sha256, digest_("abcdef"));
    for (std::uint64_t i = 0; i < 6; ++i)
        (void)this->_store.write(upload.id, "phone", i, std::string(1, "abcdef"[i]));
    EXPECT_EQ(this->_store.finish(upload.id, "phone", this->_folder / "cup.xcap").size, 6U);
}

TEST_F(UploadStoreTest, AbandonedByItsLastClaimOnly) {
    const xmesh::compute::Upload upload = this->_store.begin("phone", "cup", 6, digest_("abcdef"));
    const xmesh::compute::Upload again = this->_store.begin("phone", "cup", 6, digest_("abcdef"));

    this->_store.abandon(upload.id, upload.claim);
    EXPECT_NE(this->_store.find(upload.id, "phone"), std::nullopt);
    this->_store.abandon(upload.id, again.claim);
    EXPECT_EQ(this->_store.find(upload.id, "phone"), std::nullopt);
    EXPECT_FALSE(std::filesystem::exists(this->part_(upload.id)));
}

TEST_F(UploadStoreTest, MoreBytesThanAnnouncedRemovesTheUpload) {
    const xmesh::compute::Upload upload = this->_store.begin("phone", "cup", 4);

    EXPECT_EQ(tests::tools::code_of([&] {(void)this->_store.write(upload.id, "phone", 0, "abcde");}),
        utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(this->_store.find(upload.id, "phone"), std::nullopt);
    EXPECT_FALSE(std::filesystem::exists(this->part_(upload.id)));
}

TEST_F(UploadStoreTest, FailedWriteRemovesTheUpload) {
    const xmesh::compute::Upload upload = this->_store.begin("phone", "cup", 4);

    // A folder where the part is: it cannot be opened
    std::filesystem::remove(this->part_(upload.id));
    std::filesystem::create_directory(this->part_(upload.id));
    EXPECT_EQ(tests::tools::code_of([&] {(void)this->_store.write(upload.id, "phone", 0, "ab");}),
        utils::exception::InternalCode::Write);
    EXPECT_EQ(this->_store.find(upload.id, "phone"), std::nullopt);
}

TEST_F(UploadStoreTest, Refusals) {
    const utils::exception::InternalCode refused = utils::exception::InternalCode::InvalidArgument;
    const xmesh::compute::Upload upload = this->_store.begin("phone", "cup", 4);

    EXPECT_EQ(tests::tools::code_of([&] {(void)this->_store.begin("phone", "cup", 0);}), refused);
    EXPECT_EQ(tests::tools::code_of([&] {(void)this->_store.begin("phone", "cup", xmesh::compute::MAX_CAPTURE + 1);}), refused);
    EXPECT_EQ(tests::tools::code_of([&] {(void)this->_store.begin("phone", "cup", 4, "zz");}), refused);
    EXPECT_EQ(tests::tools::code_of([&] {(void)this->_store.write(upload.id, "phone", 1, "a");}), refused);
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

TEST_F(UploadStoreTest, PrunedWhenIdle) {
    const xmesh::compute::Upload upload = this->_store.begin("phone", "a", 4);

    this->_store.prune(std::chrono::hours(1));
    EXPECT_NE(this->_store.find(upload.id, "phone"), std::nullopt);
    this->_store.prune(std::chrono::seconds(0));
    EXPECT_EQ(this->_store.find(upload.id, "phone"), std::nullopt);
    EXPECT_FALSE(std::filesystem::exists(this->part_(upload.id)));
}

TEST_F(UploadStoreTest, ClearRemovesEveryPart) {
    const xmesh::compute::Upload upload = this->_store.begin("phone", "a", 4);

    // Left by a node that stopped before
    tests::tools::put(this->part_("0123"), "old");
    this->_store.clear();
    EXPECT_EQ(this->_store.find(upload.id, "phone"), std::nullopt);
    EXPECT_FALSE(std::filesystem::exists(this->part_(upload.id)));
    EXPECT_FALSE(std::filesystem::exists(this->part_("0123")));
}

// Accents, euro sign, emoji of 4 and 8 bytes, a combining accent: the piece may end anywhere
TEST_F(UploadStoreTest, ACharacterCutBetweenTwoPiecesArrivesWhole) {
    const std::string data = "caf\xc3\xa9 \xe2\x82\xac \xf0\x9f\x8d\x8e \xf0\x9f\x91\x8d\xf0\x9f\x8f\xbd e\xcc\x81";

    for (std::size_t cut = 1; cut < data.size(); ++cut) {
        const xmesh::compute::Upload upload = this->_store.begin("phone", "cup", data.size(), digest_(data));

        (void)this->_store.write(upload.id, "phone", 0, data.substr(0, cut));
        (void)this->_store.write(upload.id, "phone", cut, data.substr(cut));
        (void)this->_store.finish(upload.id, "phone", this->_folder / "cup.xcap");
        ASSERT_EQ(tests::tools::content(this->_folder / "cup.xcap"), data) << "cut at " << cut;
    }
}

TEST_F(UploadStoreTest, FromOneByteToOneMebibyte) {
    for (const std::size_t size: {std::size_t{1}, std::size_t{4096}, std::size_t{4097}, std::size_t{xmesh::compute::CHUNK} + 1}) {
        std::string data(size, '\0');

        for (std::size_t i = 0; i < size; ++i)
            data[i] = static_cast<char>(i * 31 + i / 251);

        const xmesh::compute::Upload upload = this->_store.begin("phone", "cup", size, digest_(data));

        for (std::size_t offset = 0; offset < size; offset += xmesh::compute::CHUNK)
            (void)this->_store.write(upload.id, "phone", offset, data.substr(offset, xmesh::compute::CHUNK));
        (void)this->_store.finish(upload.id, "phone", this->_folder / "cup.xcap");
        ASSERT_EQ(digest_(tests::tools::content(this->_folder / "cup.xcap")), digest_(data)) << size << " bytes";
    }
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

TEST(SafeLabel, OneDashForOneCharacter) {
    EXPECT_EQ(xmesh::compute::safe_label("caf\xc3\xa9 \xe2\x82\xac\xf0\x9f\x8d\x8e"), "caf----");
}
