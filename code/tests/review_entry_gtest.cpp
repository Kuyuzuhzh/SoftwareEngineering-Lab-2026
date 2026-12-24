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

Entry MakeEntry(
    EntryId id,
    BookId book_id,
    UserId submitter_id,
    EntryState state) {
    Entry entry;
    entry.id = id;
    entry.book_id = book_id;
    entry.submitter_id = submitter_id;
    entry.state = state;
    entry.type = EntryType::Income;
    entry.amount = Money{1200 + id};
    entry.occurred_at = At(1000 + static_cast<int>(id));
    entry.created_at = entry.occurred_at;
    entry.payer = L"测试付款人";
    entry.note = L"测试条目";
    if (state != EntryState::Draft) {
        entry.submitted_at = At(2000 + static_cast<int>(id));
    }
    if (state == EntryState::Accepted || state == EntryState::Rejected) {
        entry.reviewer_id = 99;
        entry.reviewed_at = At(3000 + static_cast<int>(id));
    }
    return entry;
}

DatabaseSnapshot MakeSnapshot() {
    DatabaseSnapshot snapshot;
    for (UserId id = 1; id <= 5; ++id) {
        snapshot.users.push_back(User{
            id,
            L"user" + std::to_wstring(id),
            L"用户" + std::to_wstring(id),
            "hash"});
    }

    Book open_book;
    open_book.id = 10;
    open_book.name = L"开放账本";
    open_book.creator_id = 1;
    open_book.members = {
        Membership{1, {Role::Creator, Role::Auditor}},
        Membership{2, {Role::Auditor}},
        Membership{3, {Role::Member}},
        Membership{5, {Role::Member}}};

    Book second_book;
    second_book.id = 20;
    second_book.name = L"第二账本";
    second_book.creator_id = 1;
    second_book.members = {
        Membership{1, {Role::Creator}},
        Membership{2, {Role::Auditor}}};

    Book closed_book;
    closed_book.id = 30;
    closed_book.name = L"已关闭账本";
    closed_book.creator_id = 1;
    closed_book.closed = true;
    closed_book.members = {
        Membership{1, {Role::Creator}},
        Membership{2, {Role::Auditor}}};

    snapshot.books = {open_book, second_book, closed_book};
    snapshot.entries = {
        MakeEntry(100, 10, 3, EntryState::Waiting_review),
        MakeEntry(101, 10, 3, EntryState::Draft),
        MakeEntry(102, 10, 3, EntryState::Accepted),
        MakeEntry(103, 10, 3, EntryState::Rejected),
        MakeEntry(104, 10, 3, EntryState::Deleted),
        MakeEntry(105, 20, 3, EntryState::Waiting_review),
        MakeEntry(106, 30, 3, EntryState::Waiting_review)};

    OperationLog seed_log;
    seed_log.id = 7;
    seed_log.book_id = 10;
    seed_log.actor_id = 1;
    seed_log.action = L"Seed";
    seed_log.operated_at = At(10);
    snapshot.logs.push_back(seed_log);
    return snapshot;
}

class ReviewEntryTest : public ::testing::Test {
protected:
    void SetUp() override {
        service_ = CreateLedgerService(MakeSnapshot());
        ASSERT_NE(service_, nullptr);
        concrete_ = dynamic_cast<LedgerService*>(service_.get());
        ASSERT_NE(concrete_, nullptr);
    }

    const Entry& EntryById(EntryId id) const {
        const auto& entries = concrete_->snapshot().entries;
        const auto found = std::find_if(
            entries.begin(),
            entries.end(),
            [id](const Entry& entry) { return entry.id == id; });
        EXPECT_NE(found, entries.end());
        return *found;
    }

    std::unique_ptr<ILedgerService> service_;
    LedgerService* concrete_{nullptr};
};

TEST_F(ReviewEntryTest, AcceptsWaitingEntryAndWritesReviewerMetadata) {
    const Status status =
        service_->ReviewEntry(2, 10, 100, EntryState::Accepted);

    ASSERT_EQ(status.code, ErrorCode::Ok);
    const Entry& entry = EntryById(100);
    EXPECT_EQ(entry.state, EntryState::Accepted);
    ASSERT_TRUE(entry.reviewer_id.has_value());
    EXPECT_EQ(*entry.reviewer_id, 2);
    EXPECT_TRUE(entry.reviewed_at.has_value());
}

TEST_F(ReviewEntryTest, RejectsWaitingEntryAndWritesReviewerMetadata) {
    const Status status =
        service_->ReviewEntry(2, 10, 100, EntryState::Rejected);

    ASSERT_EQ(status.code, ErrorCode::Ok);
    const Entry& entry = EntryById(100);
    EXPECT_EQ(entry.state, EntryState::Rejected);
    ASSERT_TRUE(entry.reviewer_id.has_value());
    EXPECT_EQ(*entry.reviewer_id, 2);
    EXPECT_TRUE(entry.reviewed_at.has_value());
}

TEST_F(ReviewEntryTest, AcceptWritesCompleteAuditLog) {
    const std::size_t old_log_count = concrete_->snapshot().logs.size();

    const Status status =
        service_->ReviewEntry(2, 10, 100, EntryState::Accepted);

    ASSERT_EQ(status.code, ErrorCode::Ok);
    const auto& logs = concrete_->snapshot().logs;
    ASSERT_EQ(logs.size(), old_log_count + 1);
    const OperationLog& log = logs.back();
    EXPECT_EQ(log.id, 8);
    EXPECT_EQ(log.book_id, 10);
    ASSERT_TRUE(log.entry_id.has_value());
    EXPECT_EQ(*log.entry_id, 100);
    EXPECT_EQ(log.actor_id, 2);
    EXPECT_EQ(log.action, L"ReviewAccepted");
    EXPECT_EQ(log.before_json, "{\"state\":\"Waiting_review\"}");
    EXPECT_EQ(log.after_json, "{\"state\":\"Accepted\"}");
    ASSERT_TRUE(EntryById(100).reviewed_at.has_value());
    EXPECT_EQ(log.operated_at, *EntryById(100).reviewed_at);
}

TEST_F(ReviewEntryTest, RejectWritesActionSpecificAuditLog) {
    const std::size_t old_log_count = concrete_->snapshot().logs.size();

    const Status status =
        service_->ReviewEntry(2, 10, 100, EntryState::Rejected);

    ASSERT_EQ(status.code, ErrorCode::Ok);
    const auto& logs = concrete_->snapshot().logs;
    ASSERT_EQ(logs.size(), old_log_count + 1);
    const OperationLog& log = logs.back();
    EXPECT_EQ(log.action, L"ReviewRejected");
    EXPECT_EQ(log.before_json, "{\"state\":\"Waiting_review\"}");
    EXPECT_EQ(log.after_json, "{\"state\":\"Rejected\"}");
}

TEST_F(ReviewEntryTest, RejectsNonPositiveIdentifiers) {
    const std::size_t old_log_count = concrete_->snapshot().logs.size();

    EXPECT_EQ(
        service_->ReviewEntry(0, 10, 100, EntryState::Accepted).code,
        ErrorCode::InvalidArgument);
    EXPECT_EQ(
        service_->ReviewEntry(2, 0, 100, EntryState::Accepted).code,
        ErrorCode::InvalidArgument);
    EXPECT_EQ(
        service_->ReviewEntry(2, 10, 0, EntryState::Accepted).code,
        ErrorCode::InvalidArgument);
    EXPECT_EQ(
        service_->ReviewEntry(-1, 10, 100, EntryState::Accepted).code,
        ErrorCode::InvalidArgument);

    EXPECT_EQ(EntryById(100).state, EntryState::Waiting_review);
    EXPECT_EQ(concrete_->snapshot().logs.size(), old_log_count);
}

TEST_F(ReviewEntryTest, AcceptsOnlyAcceptedOrRejectedDecision) {
    const std::size_t old_log_count = concrete_->snapshot().logs.size();

    EXPECT_EQ(
        service_->ReviewEntry(2, 10, 100, EntryState::Draft).code,
        ErrorCode::InvalidArgument);
    EXPECT_EQ(
        service_->ReviewEntry(
            2, 10, 100, EntryState::Waiting_review).code,
        ErrorCode::InvalidArgument);
    EXPECT_EQ(
        service_->ReviewEntry(2, 10, 100, EntryState::Deleted).code,
        ErrorCode::InvalidArgument);

    EXPECT_EQ(EntryById(100).state, EntryState::Waiting_review);
    EXPECT_EQ(concrete_->snapshot().logs.size(), old_log_count);
}

TEST_F(ReviewEntryTest, ReturnsNotFoundWhenBookDoesNotExist) {
    const Status status =
        service_->ReviewEntry(2, 999, 100, EntryState::Accepted);
    EXPECT_EQ(status.code, ErrorCode::NotFound);
}

TEST_F(ReviewEntryTest, ReturnsNotFoundMissingEntryOrEntryInAnotherBook) {
    EXPECT_EQ(
        service_->ReviewEntry(2, 10, 999, EntryState::Accepted).code,
        ErrorCode::NotFound);
    EXPECT_EQ(
        service_->ReviewEntry(2, 10, 105, EntryState::Accepted).code,
        ErrorCode::NotFound);
    EXPECT_EQ(EntryById(105).state, EntryState::Waiting_review);
}

TEST_F(ReviewEntryTest, ReturnsInvalidStateForClosedBook) {
    const std::size_t old_log_count = concrete_->snapshot().logs.size();
    const Status status =
        service_->ReviewEntry(2, 30, 106, EntryState::Accepted);

    EXPECT_EQ(status.code, ErrorCode::InvalidState);
    EXPECT_EQ(EntryById(106).state, EntryState::Waiting_review);
    EXPECT_EQ(concrete_->snapshot().logs.size(), old_log_count);
}

TEST_F(ReviewEntryTest, DeniesMemberWithoutAuditorRole) {
    const std::size_t old_log_count = concrete_->snapshot().logs.size();
    const Status status =
        service_->ReviewEntry(3, 10, 100, EntryState::Accepted);

    EXPECT_EQ(status.code, ErrorCode::PermissionDenied);
    EXPECT_EQ(EntryById(100).state, EntryState::Waiting_review);
    EXPECT_EQ(concrete_->snapshot().logs.size(), old_log_count);
}

TEST_F(ReviewEntryTest, DeniesActorOutsideBookMembership) {
    const Status status =
        service_->ReviewEntry(4, 10, 100, EntryState::Accepted);
    EXPECT_EQ(status.code, ErrorCode::PermissionDenied);
    EXPECT_EQ(EntryById(100).state, EntryState::Waiting_review);
}

TEST_F(ReviewEntryTest, ReturnsConflictForAlreadyAcceptedEntry) {
    const Status status =
        service_->ReviewEntry(2, 10, 102, EntryState::Rejected);

    EXPECT_EQ(status.code, ErrorCode::Conflict);
    EXPECT_EQ(EntryById(102).state, EntryState::Accepted);
    ASSERT_TRUE(EntryById(102).reviewer_id.has_value());
    EXPECT_EQ(*EntryById(102).reviewer_id, 99);
}

TEST_F(ReviewEntryTest, ReturnsConflictForAlreadyRejectedEntry) {
    const Status status =
        service_->ReviewEntry(2, 10, 103, EntryState::Accepted);

    EXPECT_EQ(status.code, ErrorCode::Conflict);
    EXPECT_EQ(EntryById(103).state, EntryState::Rejected);
    ASSERT_TRUE(EntryById(103).reviewer_id.has_value());
    EXPECT_EQ(*EntryById(103).reviewer_id, 99);
}

TEST_F(ReviewEntryTest, ReturnsInvalidStateForDraftAndDeletedEntries) {
    EXPECT_EQ(
        service_->ReviewEntry(2, 10, 101, EntryState::Accepted).code,
        ErrorCode::InvalidState);
    EXPECT_EQ(
        service_->ReviewEntry(2, 10, 104, EntryState::Accepted).code,
        ErrorCode::InvalidState);
    EXPECT_EQ(EntryById(101).state, EntryState::Draft);
    EXPECT_EQ(EntryById(104).state, EntryState::Deleted);
}

TEST_F(ReviewEntryTest, AllowsCreatorWhoAlsoHasAuditorRole) {
    const Status status =
        service_->ReviewEntry(1, 10, 100, EntryState::Accepted);

    ASSERT_EQ(status.code, ErrorCode::Ok);
    EXPECT_EQ(EntryById(100).state, EntryState::Accepted);
    ASSERT_TRUE(EntryById(100).reviewer_id.has_value());
    EXPECT_EQ(*EntryById(100).reviewer_id, 1);
}

TEST_F(ReviewEntryTest, CannotReviewSameEntryTwiceAfterSuccess) {
    const std::size_t old_log_count = concrete_->snapshot().logs.size();
    ASSERT_EQ(
        service_->ReviewEntry(2, 10, 100, EntryState::Accepted).code,
        ErrorCode::Ok);
    const auto first_reviewed_at = EntryById(100).reviewed_at;

    const Status second =
        service_->ReviewEntry(2, 10, 100, EntryState::Rejected);

    EXPECT_EQ(second.code, ErrorCode::Conflict);
    EXPECT_EQ(EntryById(100).state, EntryState::Accepted);
    ASSERT_TRUE(EntryById(100).reviewer_id.has_value());
    EXPECT_EQ(*EntryById(100).reviewer_id, 2);
    EXPECT_EQ(EntryById(100).reviewed_at, first_reviewed_at);
    EXPECT_EQ(concrete_->snapshot().logs.size(), old_log_count + 1);
}

} // namespace
} // namespace ledger
