// uses-cert: stamp-file GOLD F1D9-5485-8032-7F22
/// @file
/// Tests of the channel of the AT commands of the BT1058.
#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <string_view>

#include "bt1058/bt_channel_constants.hpp"
#include "bt1058/bt_command_channel.hpp"
#include "bt1058/bt_event.hpp"
#include "bt_instants.hpp"
#include "bt_test_constants.hpp"

namespace {

using bt1058::BtAnswerOutcome;
using bt1058::BtCommandChannel;
using bt1058::BtCommandOwner;
using bt1058::kBtCommandTimeoutMs;
using bt1058_test::at;
using bt1058_test::kStartMs;

/// Gives the channel the event of one line of the module.
// uses-cert: stamp GOLD 4C54-A5CB-F002-F324
void feed(BtCommandChannel& channel, std::string_view line)
{
    channel.onEvent(bt1058::parseBtLine(line));
}

/// A channel with a command of the owner written at kStartMs.
// uses-cert: stamp GOLD 4551-A167-9AF4-14FB
BtCommandChannel busyWith(BtCommandOwner owner)
{
    BtCommandChannel channel;
    channel.submit(owner, at(kStartMs));
    return channel;
}

/// Checks the answer of the channel.
// uses-cert: stamp GOLD 8E6A-4190-7CF9-DD7E
void expectAnswer(const BtCommandChannel& channel, BtCommandOwner owner,
                  BtAnswerOutcome outcome)
{
    ASSERT_TRUE(channel.answer().has_value());
    EXPECT_EQ(channel.answer()->owner, owner);
    EXPECT_EQ(channel.answer()->outcome, outcome);
}

// uses-cert: stamp GOLD B1DF-E0CC-C0DC-581E
TEST(BtCommandChannel, StartsIdleWithNoAnswer)
{
    const BtCommandChannel channel;
    EXPECT_TRUE(channel.isIdle());
    EXPECT_FALSE(channel.answer().has_value());
    EXPECT_EQ(channel.rejected(), 0);
    EXPECT_EQ(channel.unexpected(), 0);
}

// uses-cert: stamp GOLD 58EC-3B81-74A6-2F36
TEST(BtCommandChannel, OkEndsTheCommandOfItsOwner)
{
    BtCommandChannel channel = busyWith(BtCommandOwner::Pairing);
    EXPECT_FALSE(channel.isIdle());
    feed(channel, "OK");
    EXPECT_TRUE(channel.isIdle());
    expectAnswer(channel, BtCommandOwner::Pairing, BtAnswerOutcome::Ok);
}

// uses-cert: stamp GOLD 7BEF-F027-C8E0-9A66
TEST(BtCommandChannel, ErrorEndsTheCommandOfItsOwner)
{
    BtCommandChannel channel = busyWith(BtCommandOwner::Settings);
    feed(channel, "ERROR");
    EXPECT_TRUE(channel.isIdle());
    expectAnswer(channel, BtCommandOwner::Settings, BtAnswerOutcome::Error);
}

// uses-cert: stamp GOLD 6403-6AA3-07EA-E138
TEST(BtCommandChannel, AConsumedAnswerIsGone)
{
    BtCommandChannel channel = busyWith(BtCommandOwner::Ping);
    feed(channel, "OK");
    channel.consumeAnswer();
    EXPECT_FALSE(channel.answer().has_value());
}

// uses-cert: stamp GOLD E143-C5A5-07C0-7DB1
TEST(BtCommandChannel, ASecondSubmitIsRejected)
{
    BtCommandChannel channel = busyWith(BtCommandOwner::Audio);
    channel.submit(BtCommandOwner::Ping, at(kStartMs + 1));
    EXPECT_EQ(channel.rejected(), 1);
    feed(channel, "OK");
    expectAnswer(channel, BtCommandOwner::Audio, BtAnswerOutcome::Ok);
}

// uses-cert: stamp GOLD 05BD-8FE7-4EA7-48AB
TEST(BtCommandChannel, ARejectedSubmitDoesNotRenewTheTime)
{
    BtCommandChannel channel = busyWith(BtCommandOwner::Audio);
    channel.submit(BtCommandOwner::Audio, at(kStartMs + 1));
    channel.tick(at(kStartMs + kBtCommandTimeoutMs));
    expectAnswer(channel, BtCommandOwner::Audio, BtAnswerOutcome::TimedOut);
}

// uses-cert: stamp GOLD 42CE-5D41-0BAB-2D85
TEST(BtCommandChannel, TimesOutExactlyAtItsTime)
{
    BtCommandChannel channel = busyWith(BtCommandOwner::Ping);
    channel.tick(at(kStartMs + kBtCommandTimeoutMs - 1));
    EXPECT_FALSE(channel.isIdle());
    EXPECT_FALSE(channel.answer().has_value());
    channel.tick(at(kStartMs + kBtCommandTimeoutMs));
    EXPECT_TRUE(channel.isIdle());
    expectAnswer(channel, BtCommandOwner::Ping, BtAnswerOutcome::TimedOut);
}

// uses-cert: stamp GOLD 9481-FB36-F3C1-4921
TEST(BtCommandChannel, TimesOutAcrossTheWrapOfTheTime)
{
    const std::int64_t startMs =
        std::numeric_limits<std::uint32_t>::max() -
        bt1058_test::kWrapMarginMs;
    BtCommandChannel channel;
    channel.submit(BtCommandOwner::Settings, at(startMs));
    channel.tick(at(startMs + 1));
    channel.tick(at(startMs + kBtCommandTimeoutMs - 1));
    EXPECT_FALSE(channel.isIdle());
    channel.tick(at(startMs + kBtCommandTimeoutMs));
    expectAnswer(channel, BtCommandOwner::Settings,
                 BtAnswerOutcome::TimedOut);
}

// uses-cert: stamp GOLD DDD8-B01F-35C1-2477
TEST(BtCommandChannel, TickWhenIdleGivesNoAnswer)
{
    BtCommandChannel channel;
    channel.tick(at(kStartMs + kBtCommandTimeoutMs));
    EXPECT_FALSE(channel.answer().has_value());
}

// uses-cert: stamp GOLD 7567-BC94-43BF-B1D7
TEST(BtCommandChannel, AnOkNotAwaitedIsCountedAndIgnored)
{
    BtCommandChannel channel;
    feed(channel, "OK");
    feed(channel, "ERROR");
    EXPECT_EQ(channel.unexpected(), 2);
    EXPECT_FALSE(channel.answer().has_value());
    EXPECT_TRUE(channel.isIdle());
}

// uses-cert: stamp GOLD EB5A-16A7-A768-3A92
TEST(BtCommandChannel, ResetDropsTheCommandAndKeepsTheCounters)
{
    BtCommandChannel channel;
    feed(channel, "OK");
    channel.submit(BtCommandOwner::Audio, at(kStartMs));
    channel.submit(BtCommandOwner::Audio, at(kStartMs));
    channel.reset();
    EXPECT_TRUE(channel.isIdle());
    channel.tick(at(kStartMs + kBtCommandTimeoutMs));
    EXPECT_FALSE(channel.answer().has_value());
    EXPECT_EQ(channel.rejected(), 1);
    EXPECT_EQ(channel.unexpected(), 1);
}

// uses-cert: stamp GOLD 45BC-807F-C96E-2BE7
TEST(BtCommandChannel, ResetDropsTheAnswer)
{
    BtCommandChannel channel = busyWith(BtCommandOwner::Ping);
    feed(channel, "OK");
    channel.reset();
    EXPECT_FALSE(channel.answer().has_value());
}

// uses-cert: stamp GOLD 1E8E-21C7-704A-4F8C
TEST(BtCommandChannel, OtherLinesDoNotEndTheCommand)
{
    BtCommandChannel channel = busyWith(BtCommandOwner::Settings);
    for (const std::string_view line :
         {"+A2DPSTAT=3", "+MODCFG=1", "+VER=1", "+PAIR=1", "+DEVSTAT=1",
          "noise"}) {
        feed(channel, line);
        EXPECT_FALSE(channel.isIdle()) << line;
        EXPECT_FALSE(channel.answer().has_value()) << line;
    }
    EXPECT_EQ(channel.unexpected(), 0);
}

// uses-cert: stamp GOLD 17F4-496F-2F53-714D
TEST(BtCommandChannel, ASlowCommandEndsAtItsOwnBudget)
{
    BtCommandChannel channel;
    channel.submit(BtCommandOwner::Settings, at(kStartMs),
                   core::Delay<core::ms>{bt1058_test::kSlowBudgetMs});
    channel.tick(at(kStartMs + kBtCommandTimeoutMs));
    EXPECT_FALSE(channel.isIdle());
    channel.tick(at(kStartMs + bt1058_test::kSlowBudgetMs));
    expectAnswer(channel, BtCommandOwner::Settings, BtAnswerOutcome::TimedOut);
}

}  // namespace
