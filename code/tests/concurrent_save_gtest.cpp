#include "datastore/FileDataStore.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <string>
#include <system_error>
#include <thread>

namespace ledger {
namespace {

DatabaseSnapshot MakeSnapshot(
    UserId user_id,
    const std::wstring& username,
    char marker,
    std::size_t payload_size) {
    DatabaseSnapshot snapshot;
    snapshot.users.push_back(User{
        user_id,
        username,
        L"用户" + std::to_wstring(user_id),
        std::string(payload_size, marker)});
    return snapshot;
}

bool Matches(
    const DatabaseSnapshot& snapshot,
    UserId user_id,
    const std::wstring& username,
    char marker,
    std::size_t payload_size) {
    if (snapshot.users.size() != 1) {
        return false;
    }
    const User& user = snapshot.users.front();
    return user.id == user_id &&
           user.username == username &&
           user.password_hash.size() == payload_size &&
           std::all_of(
               user.password_hash.begin(),
               user.password_hash.end(),
               [marker](char value) { return value == marker; });
}

class ConcurrentSaveTest : public ::testing::Test {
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
                (L"shared-ledger-concurrent-" +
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

TEST_F(
    ConcurrentSaveTest,
    ConcurrentSavesProduceCompleteSnapshotAndLeaveNoTemporaryFiles) {
    constexpr std::size_t kPayloadA = 32768;
    constexpr std::size_t kPayloadB = 49152;
    const auto snapshot_a =
        MakeSnapshot(1, L"snapshot-a", 'A', kPayloadA);
    const auto snapshot_b =
        MakeSnapshot(2, L"snapshot-b", 'B', kPayloadB);

    FileDataStore store_a(root_);
    FileDataStore store_b(root_);
    std::atomic<int> ready{0};
    std::atomic<bool> start{false};
    std::atomic<int> failures{0};

    const auto worker = [&](FileDataStore& store,
                            const DatabaseSnapshot& snapshot) {
        ready.fetch_add(1, std::memory_order_release);
        while (!start.load(std::memory_order_acquire)) {
            std::this_thread::yield();
        }
        for (int iteration = 0; iteration < 30; ++iteration) {
            const Status status =
                store.Save("data/ledger.json", snapshot);
            if (status.code != ErrorCode::Ok) {
                failures.fetch_add(1, std::memory_order_relaxed);
            }
        }
    };

    std::thread first(worker, std::ref(store_a), std::cref(snapshot_a));
    std::thread second(worker, std::ref(store_b), std::cref(snapshot_b));
    while (ready.load(std::memory_order_acquire) < 2) {
        std::this_thread::yield();
    }
    start.store(true, std::memory_order_release);
    first.join();
    second.join();

    EXPECT_EQ(failures.load(), 0);

    const auto loaded = store_a.Load("data/ledger.json");
    ASSERT_EQ(loaded.status.code, ErrorCode::Ok);
    ASSERT_TRUE(loaded.value.has_value());
    const bool is_a = Matches(
        *loaded.value, 1, L"snapshot-a", 'A', kPayloadA);
    const bool is_b = Matches(
        *loaded.value, 2, L"snapshot-b", 'B', kPayloadB);
    EXPECT_TRUE(is_a || is_b);

    std::size_t files = 0;
    std::error_code error;
    for (const auto& entry :
         std::filesystem::directory_iterator(data_directory_, error)) {
        ASSERT_FALSE(error);
        ++files;
        EXPECT_EQ(entry.path().filename(), L"ledger.json");
    }
    ASSERT_FALSE(error);
    EXPECT_EQ(files, 1u);
}

} // namespace
} // namespace ledger
