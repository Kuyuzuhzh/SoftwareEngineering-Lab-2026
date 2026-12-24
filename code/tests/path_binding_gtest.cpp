#include "datastore/FileDataStore.h"
#include "service/LedgerService.h"

#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <memory>
#include <string>
#include <system_error>

namespace ledger {
namespace {

std::filesystem::path unique_temp_directory(const std::wstring& name) {
    std::error_code error;
    const auto temp = std::filesystem::temp_directory_path(error);
    EXPECT_FALSE(error);
    const auto stamp = std::chrono::steady_clock::now()
                           .time_since_epoch()
                           .count();
    return temp / (name + L"-" + std::to_wstring(stamp));
}

DatabaseSnapshot MakeSnapshot() {
    DatabaseSnapshot snapshot;
    snapshot.users.push_back(
        User{1, L"creator", L"创建者", "hash-1"});
    return snapshot;
}

class PathBindingTest : public ::testing::Test {
protected:
    void SetUp() override {
        std::error_code error;
        original_directory_ = std::filesystem::current_path(error);
        ASSERT_FALSE(error);

        root_a_ = unique_temp_directory(L"shared-ledger-root-a");
        root_b_ = unique_temp_directory(L"shared-ledger-root-b");
        std::filesystem::create_directories(root_a_ / "data", error);
        ASSERT_FALSE(error);
        std::filesystem::create_directories(root_b_ / "data", error);
        ASSERT_FALSE(error);
    }

    void TearDown() override {
        std::error_code error;
        std::filesystem::current_path(original_directory_, error);
        std::filesystem::remove_all(root_a_, error);
        std::filesystem::remove_all(root_b_, error);
    }

    std::filesystem::path original_directory_;
    std::filesystem::path root_a_;
    std::filesystem::path root_b_;
};

TEST_F(PathBindingTest, FileDataStoreKeepsBoundRootAfterWorkingDirectoryChanges) {
    FileDataStore store(root_a_);
    auto snapshot = MakeSnapshot();

    ASSERT_EQ(store.Save("data/ledger.json", snapshot).code, ErrorCode::Ok);

    std::error_code error;
    std::filesystem::current_path(root_b_, error);
    ASSERT_FALSE(error);

    const auto loaded = store.Load("data/ledger.json");
    ASSERT_EQ(loaded.status.code, ErrorCode::Ok);
    ASSERT_TRUE(loaded.value.has_value());
    ASSERT_EQ(loaded.value->users.size(), 1u);

    snapshot.users.push_back(
        User{2, L"member", L"成员", "hash-2"});
    ASSERT_EQ(store.Save("data/ledger.json", snapshot).code, ErrorCode::Ok);

    EXPECT_TRUE(std::filesystem::exists(root_a_ / "data" / "ledger.json"));
    EXPECT_FALSE(std::filesystem::exists(root_b_ / "data" / "ledger.json"));
}

TEST_F(PathBindingTest, OpenAndPersistStayInInitialWorkspaceAfterCwdChange) {
    FileDataStore seed_store(root_a_);
    ASSERT_EQ(
        seed_store.Save("data/ledger.json", MakeSnapshot()).code,
        ErrorCode::Ok);

    std::error_code error;
    std::filesystem::current_path(root_a_, error);
    ASSERT_FALSE(error);

    LedgerService service(
        std::make_unique<FileDataStore>(root_a_));
    ASSERT_EQ(service.Open("data/ledger.json").code, ErrorCode::Ok);

    std::filesystem::current_path(root_b_, error);
    ASSERT_FALSE(error);

    const auto created = service.CreateBook(1, L"绑定账本");
    ASSERT_EQ(created.status.code, ErrorCode::Ok);

    const auto persisted = seed_store.Load("data/ledger.json");
    ASSERT_EQ(persisted.status.code, ErrorCode::Ok);
    ASSERT_TRUE(persisted.value.has_value());
    ASSERT_EQ(persisted.value->books.size(), 1u);
    EXPECT_EQ(persisted.value->books.front().name, L"绑定账本");
    EXPECT_FALSE(std::filesystem::exists(root_b_ / "data" / "ledger.json"));
}

TEST_F(PathBindingTest, SaveAsUsesCapturedWorkspaceRootNotLaterCwd) {
    std::error_code error;
    std::filesystem::current_path(root_a_, error);
    ASSERT_FALSE(error);

    LedgerService service(
        std::make_unique<FileDataStore>(root_a_),
        MakeSnapshot());

    std::filesystem::current_path(root_b_, error);
    ASSERT_FALSE(error);

    ASSERT_EQ(service.SaveAs("data/saved.json").code, ErrorCode::Ok);
    const auto created = service.CreateBook(1, L"保存后绑定");
    ASSERT_EQ(created.status.code, ErrorCode::Ok);

    FileDataStore verifier(root_a_);
    const auto persisted = verifier.Load("data/saved.json");
    ASSERT_EQ(persisted.status.code, ErrorCode::Ok);
    ASSERT_TRUE(persisted.value.has_value());
    ASSERT_EQ(persisted.value->books.size(), 1u);
    EXPECT_EQ(persisted.value->books.front().name, L"保存后绑定");
    EXPECT_FALSE(std::filesystem::exists(root_b_ / "data" / "saved.json"));
}

} // namespace
} // namespace ledger
