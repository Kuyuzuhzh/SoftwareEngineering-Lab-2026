#include "datastore/FileDataStore.h"

#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace ledger {
namespace {

constexpr std::uintmax_t kMaximumSnapshotBytes =
    16u * 1024u * 1024u;

DatabaseSnapshot MakeSnapshot() {
    DatabaseSnapshot snapshot;
    snapshot.users.push_back(
        User{1, L"creator", L"创建者", "hash-1"});
    return snapshot;
}

class LoadLimitsTest : public ::testing::Test {
protected:
    void SetUp() override {
        std::error_code error;
        original_directory_ = std::filesystem::current_path(error);
        ASSERT_FALSE(error);
        const auto temp = std::filesystem::temp_directory_path(error);
        ASSERT_FALSE(error);
        const auto stamp = std::chrono::steady_clock::now()
                               .time_since_epoch()
                               .count();
        root_ = temp /
                (L"shared-ledger-load-limit-" +
                 std::to_wstring(stamp));
        data_directory_ = root_ / "data";
        std::filesystem::create_directories(data_directory_, error);
        ASSERT_FALSE(error);
    }

    void TearDown() override {
        std::error_code error;
        std::filesystem::current_path(original_directory_, error);
        std::filesystem::remove_all(root_, error);
    }

    std::filesystem::path original_directory_;
    std::filesystem::path root_;
    std::filesystem::path data_directory_;
};

TEST_F(LoadLimitsTest, RejectsOversizedSnapshotBeforeParsing) {
    FileDataStore store(root_);
    const auto path = data_directory_ / "oversized.json";
    {
        std::ofstream output{path, std::ios::binary};
        ASSERT_TRUE(output.good());
    }

    std::error_code error;
    std::filesystem::resize_file(
        path, kMaximumSnapshotBytes + 1, error);
    ASSERT_FALSE(error);

    const auto loaded = store.Load("data/oversized.json");

    EXPECT_EQ(loaded.status.code, ErrorCode::LimitExceeded);
    EXPECT_FALSE(loaded.value.has_value());
}

TEST_F(LoadLimitsTest, LoadsValidSnapshotWithinLimit) {
    FileDataStore store(root_);
    ASSERT_EQ(
        store.Save("data/valid.json", MakeSnapshot()).code,
        ErrorCode::Ok);

    const auto loaded = store.Load("data/valid.json");

    ASSERT_EQ(loaded.status.code, ErrorCode::Ok);
    ASSERT_TRUE(loaded.value.has_value());
    ASSERT_EQ(loaded.value->users.size(), 1u);
    EXPECT_EQ(loaded.value->users.front().id, 1);
}

TEST_F(LoadLimitsTest, ConvertsMalformedSmallFileToErrorStatus) {
    FileDataStore store(root_);
    const auto path = data_directory_ / "malformed.json";
    {
        std::ofstream output{path, std::ios::binary};
        ASSERT_TRUE(output.good());
        output << "{\"schema_version\":\"invalid\"}";
    }

    const auto loaded = store.Load("data/malformed.json");

    EXPECT_EQ(loaded.status.code, ErrorCode::DataCorrupted);
    EXPECT_FALSE(loaded.value.has_value());
}

} // namespace
} // namespace ledger
