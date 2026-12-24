#include "ledger/service/ILedgerService.h"
#include "service/LedgerService.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace ledger {
namespace {

TimePoint At(int seconds) {
    return TimePoint{std::chrono::seconds{seconds}};
}

Entry MakeStoredEntry(
    EntryId id,
    BookId book_id,
    UserId submitter_id,
    int occurred_at_seconds) {
    Entry entry;
    entry.id = id;
    entry.book_id = book_id;
    entry.submitter_id = submitter_id;
    entry.state = EntryState::Accepted;
    entry.type = EntryType::Income;
    entry.amount = Money{1000 + id};
    entry.occurred_at = At(occurred_at_seconds);
    entry.created_at = entry.occurred_at;
    entry.submitted_at = At(occurred_at_seconds + 1);
    entry.payer = L"容量测试";
    entry.note = L"历史条目";
    entry.reviewer_id = 1;
    entry.reviewed_at = At(occurred_at_seconds + 2);
    return entry;
}

OperationLog MakeSubmittedLog(
    LogId id,
    BookId book_id,
    EntryId entry_id,
    int operated_at_seconds) {
    OperationLog log;
    log.id = id;
    log.book_id = book_id;
    log.entry_id = entry_id;
    log.actor_id = 1;
    log.action = L"ReviewAccepted";
    log.operated_at = At(operated_at_seconds);
    log.before_json = "{\"state\":\"Waiting_review\"}";
    log.after_json = "{\"state\":\"Accepted\"}";
    return log;
}

DatabaseSnapshot MakeCapacitySnapshot(
    std::vector<Book> books,
    std::vector<Entry> entries) {
    DatabaseSnapshot snapshot;
    snapshot.users = {
        User{1, L"creator", L"创建者", "hash-1"},
        User{2, L"member", L"成员", "hash-2"},
        User{3, L"actor", L"操作人", "hash-3"}};
    snapshot.books = std::move(books);
    snapshot.logs.reserve(entries.size());
    for (const Entry& entry : entries) {
        snapshot.logs.push_back(MakeSubmittedLog(
            entry.id,
            entry.book_id,
            entry.id,
            100000 + static_cast<int>(entry.id)));
    }
    snapshot.entries = std::move(entries);
    return snapshot;
}

Book MakeBook(BookId id, bool closed = false) {
    Book book;
    book.id = id;
    book.name = L"账本" + std::to_wstring(id);
    book.creator_id = 1;
    book.closed = closed;
    book.members = {
        Membership{1, {Role::Creator}},
        Membership{3, {Role::Member}}};
    return book;
}

Entry MakeDraft(BookId book_id, UserId submitter_id) {
    Entry draft;
    draft.book_id = book_id;
    draft.submitter_id = submitter_id;
    draft.type = EntryType::Income;
    draft.amount = Money{5000};
    draft.occurred_at = At(900000);
    draft.payer = L"当前付款人";
    draft.note = L"新增草稿";
    return draft;
}

class CapacityCleanupTest : public ::testing::Test {
protected:
    void SetUp() override {
        books_ = {MakeBook(10), MakeBook(20), MakeBook(30, true)};
        entries_.push_back(MakeStoredEntry(1, 30, 3, 1));
        entries_.push_back(MakeStoredEntry(2, 20, 3, 2));
        entries_.reserve(2000);
        for (EntryId id = 3; id <= 2000; ++id) {
            entries_.push_back(MakeStoredEntry(
                id, 10, 3, 100 + static_cast<int>(id)));
        }
        ASSERT_EQ(entries_.size(), 2000u);

        service_ = CreateLedgerService(MakeCapacitySnapshot(books_, entries_));
        ASSERT_NE(service_, nullptr);
        concrete_ = dynamic_cast<LedgerService*>(service_.get());
        ASSERT_NE(concrete_, nullptr);
    }

    const Entry* FindEntry(EntryId id) const {
        const auto& entries = concrete_->snapshot().entries;
        const auto found = std::find_if(
            entries.begin(),
            entries.end(),
            [id](const Entry& entry) { return entry.id == id; });
        return found == entries.end() ? nullptr : &*found;
    }

    bool HasLogForEntry(EntryId id) const {
        const auto& logs = concrete_->snapshot().logs;
        return std::any_of(
            logs.begin(),
            logs.end(),
            [id](const OperationLog& log) {
                return log.entry_id.has_value() && *log.entry_id == id;
            });
    }

    std::vector<Book> books_;
    std::vector<Entry> entries_;
    std::unique_ptr<ILedgerService> service_;
    LedgerService* concrete_{nullptr};
};

TEST_F(CapacityCleanupTest, CleanupDoesNotDeleteOtherOpenOrClosedBookEntries) {
    const EntryId new_id =
        std::max_element(
            entries_.begin(),
            entries_.end(),
            [](const Entry& left, const Entry& right) {
                return left.id < right.id;
            })
            ->id +
        1;

    const Result<Entry> added =
        service_->AddEntry(3, MakeDraft(10, 3));

    ASSERT_EQ(added.status.code, ErrorCode::Ok);
    ASSERT_TRUE(added.value.has_value());
    EXPECT_EQ(added.value->id, new_id);
    EXPECT_EQ(concrete_->snapshot().entries.size(), 2000u);

    // The closed-book and other-open-book entries must remain intact.
    EXPECT_NE(FindEntry(1), nullptr);
    EXPECT_NE(FindEntry(2), nullptr);
    EXPECT_TRUE(HasLogForEntry(1));
    EXPECT_TRUE(HasLogForEntry(2));

    // The oldest entry in the target book is the only cleanup candidate.
    EXPECT_EQ(FindEntry(3), nullptr);
    EXPECT_FALSE(HasLogForEntry(3));
    EXPECT_NE(FindEntry(4), nullptr);
    EXPECT_NE(FindEntry(new_id), nullptr);
}

TEST_F(CapacityCleanupTest, ReturnsLimitExceededWhenTargetBookHasNoEntry) {
    // Remove every entry from the target open book while keeping the global
    // snapshot at capacity in another open book.
    books_ = {MakeBook(10), MakeBook(20)};
    std::vector<Entry> entries;
    entries.reserve(2000);
    for (EntryId id = 1; id <= 2000; ++id) {
        entries.push_back(MakeStoredEntry(
            id, 20, 3, 100 + static_cast<int>(id)));
    }

    auto local_service =
        CreateLedgerService(MakeCapacitySnapshot(books_, std::move(entries)));
    ASSERT_NE(local_service, nullptr);
    auto* local_concrete = dynamic_cast<LedgerService*>(local_service.get());
    ASSERT_NE(local_concrete, nullptr);

    const Result<Entry> added =
        local_service->AddEntry(3, MakeDraft(10, 3));

    ASSERT_EQ(added.status.code, ErrorCode::LimitExceeded);
    EXPECT_FALSE(added.value.has_value());
    EXPECT_EQ(local_concrete->snapshot().entries.size(), 2000u);
    EXPECT_EQ(local_concrete->snapshot().logs.size(), 2000u);
    for (const Entry& entry : local_concrete->snapshot().entries) {
        EXPECT_EQ(entry.book_id, 20);
    }
}

} // namespace
} // namespace ledger
