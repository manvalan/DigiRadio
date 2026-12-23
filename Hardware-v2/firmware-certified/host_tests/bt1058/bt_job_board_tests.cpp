// uses-cert: stamp-file GOLD F7F8-11ED-9D95-A59C
/// @file
/// Tests of the board of the orders, also across two tasks.
#include <gtest/gtest.h>

#include <atomic>
#include <thread>

#include "bt1058/bt_job_board.hpp"
#include "bt1058/bt_speaker_lines.hpp"
#include "bt_service_rig.hpp"

namespace {

using bt1058::BtJobActivity;
using bt1058::BtJobBoard;
using bt1058::BtJobFailure;
using bt1058::BtJobOrigin;
using bt1058::UserStop;

const bt1058::BtOrder kDrop = bt1058::BtDisconnectOrder{};

// uses-cert: stamp GOLD 08C3-598E-1056-603E
bt1058::BtOrder connection()
{
    return bt1058::BtConnectOrder{
        *bt1058::parseBtMac("000C8A000001"),
        core::Delay<core::ms>{bt1058_test::kConnectBudgetMs}};
}

// uses-cert: stamp GOLD 0CBB-F852-6A0C-F727
bt1058::BtJobReceipt give(BtJobBoard& board, const bt1058::BtOrder& order,
                          BtJobOrigin origin)
{
    bt1058::BtJobReceipt receipt = std::unexpected(BtJobFailure::Busy);
    board.submit(order, origin, receipt);
    return receipt;
}

// uses-cert: stamp GOLD 92F9-1055-2242-238B
std::optional<BtJobFailure> failureOf(const BtJobBoard& board,
                                      bt1058::BtJobId id)
{
    const auto report = board.collect(id);
    if (!report || report->has_value()) {
        return std::nullopt;
    }
    return report->error();
}

// uses-cert: stamp GOLD 4FA8-F23D-86F3-A900
TEST(BtJobBoard, OneOrderOfTheUserAtATime)
{
    BtJobBoard board;
    bt1058::BtSpeakerJob job;
    ASSERT_TRUE(give(board, kDrop, BtJobOrigin::User).has_value());
    EXPECT_EQ(give(board, kDrop, BtJobOrigin::User).error(),
              BtJobFailure::Busy);
    board.exchange(job);
    EXPECT_TRUE(job.isExclusive());
    EXPECT_EQ(give(board, kDrop, BtJobOrigin::Auto).error(),
              BtJobFailure::Busy);
}

// uses-cert: stamp GOLD 032C-70EC-B16E-B6D7
TEST(BtJobBoard, TheEndIsCollectedAndTheBoardIsFreeAgain)
{
    BtJobBoard board;
    bt1058::BtSpeakerJob job;
    const auto id = give(board, kDrop, BtJobOrigin::User);
    ASSERT_TRUE(id.has_value());
    board.exchange(job);
    EXPECT_FALSE(board.collect(*id).has_value());
    job.abort(BtJobFailure::NotReady);
    board.exchange(job);
    EXPECT_EQ(failureOf(board, *id), BtJobFailure::NotReady);
    EXPECT_TRUE(give(board, kDrop, BtJobOrigin::User).has_value());
}

// uses-cert: stamp GOLD EA00-E806-ED59-FBFB
TEST(BtJobBoard, TheUserTakesBackWhatTheRadioDoesByItself)
{
    BtJobBoard board;
    bt1058::BtSpeakerJob job;
    const auto own = give(board, connection(), BtJobOrigin::Auto);
    ASSERT_TRUE(own.has_value());
    board.exchange(job);
    const auto user = give(board, kDrop, BtJobOrigin::User);
    ASSERT_TRUE(user.has_value());
    board.exchange(job);
    EXPECT_EQ(failureOf(board, *own), BtJobFailure::Aborted);
    EXPECT_TRUE(job.isExclusive());
    EXPECT_FALSE(board.collect(*user).has_value());
}

// uses-cert: stamp GOLD D7B7-1506-EC1D-D63C
TEST(BtJobBoard, AWaitingOrderOfTheRadioIsReplaced)
{
    BtJobBoard board;
    const auto own = give(board, connection(), BtJobOrigin::Auto);
    ASSERT_TRUE(own.has_value());
    ASSERT_TRUE(give(board, kDrop, BtJobOrigin::User).has_value());
    EXPECT_EQ(failureOf(board, *own), BtJobFailure::Aborted);
}

// uses-cert: stamp GOLD 5706-B5FF-DF64-E2CC
TEST(BtJobBoard, ACancelledOrderEnds)
{
    BtJobBoard board;
    bt1058::BtSpeakerJob job;
    const auto id = give(board, connection(), BtJobOrigin::User);
    ASSERT_TRUE(id.has_value());
    board.exchange(job);
    board.cancel(*id);
    board.exchange(job);
    EXPECT_EQ(failureOf(board, *id), BtJobFailure::Aborted);
}

// uses-cert: stamp GOLD 881A-E04C-C37A-A49D
TEST(BtJobBoard, ACancelBeforeTheStartNeverStartsIt)
{
    BtJobBoard board;
    bt1058::BtSpeakerJob job;
    const auto id = give(board, connection(), BtJobOrigin::User);
    ASSERT_TRUE(id.has_value());
    board.cancel(*id);
    board.exchange(job);
    EXPECT_FALSE(job.isExclusive());
    EXPECT_EQ(failureOf(board, *id), BtJobFailure::Aborted);
}

// uses-cert: stamp GOLD CB9A-95A4-FD4B-DF80
TEST(BtJobBoard, TellsTheActivityAndTheWishToStayDisconnected)
{
    BtJobBoard board;
    bt1058::BtSpeakerJob job;
    EXPECT_EQ(board.activity(), BtJobActivity::None);
    ASSERT_TRUE(give(board, connection(), BtJobOrigin::User).has_value());
    EXPECT_EQ(board.activity(), BtJobActivity::Connect);
    board.exchange(job);
    EXPECT_EQ(board.activity(), BtJobActivity::Connect);
    job.abort(BtJobFailure::Aborted);
    board.exchange(job);
    ASSERT_TRUE(give(board, kDrop, BtJobOrigin::User).has_value());
    EXPECT_EQ(board.userStop(), UserStop::Asked);
    EXPECT_EQ(board.activity(), BtJobActivity::None);
    board.rearm();
    EXPECT_EQ(board.userStop(), UserStop::None);
}

// uses-cert: stamp GOLD 9A7E-2407-5214-F33B
TEST(BtJobBoard, TwoTasksMeetWithoutARace)
{
    BtJobBoard board;
    std::atomic<bool> running{true};
    std::thread module([&board, &running] {
        bt1058::BtSpeakerJob job;
        while (running.load()) {
            board.exchange(job);
            job.abort(BtJobFailure::Refused);
            std::this_thread::yield();
        }
    });
    for (std::uint32_t round = 0; round < bt1058_test::kRounds; ++round) {
        const auto id = give(board, connection(), BtJobOrigin::User);
        EXPECT_TRUE(id.has_value());
        while (id && !board.collect(*id).has_value()) {
            std::ignore = board.activity();
            std::this_thread::yield();
        }
    }
    running.store(false);
    module.join();
}

}  // namespace
