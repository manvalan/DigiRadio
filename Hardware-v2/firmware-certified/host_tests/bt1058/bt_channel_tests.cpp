// uses-cert: stamp-file GOLD 410A-2E0A-66E5-110B
/// @file
/// Tests of the channel of the AT commands of the BT1058.
#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <string_view>

#include "bt1058/bt_channel_constants.hpp"
#include "bt1058/bt_command_channel.hpp"
#include "bt1058/bt_event.hpp"
#include "bt_test_constants.hpp"

namespace {

using bt1058::BtAnswerOutcome;
using bt1058::BtCommandChannel;
using bt1058::BtCommandOwner;
using bt1058::kBtCommandTimeoutMs;
using bt1058_test::kStartMs;

/// Gives the channel the event of one line of the module.
// uses-cert: stamp GOLD 4C54-A5CB-F002-F324
void feed(BtCommandChannel& channel, std::string_view line)
{
    channel.onEvent(bt1058::parseBtLine(line));
}

/// A channel with a command of the owner written at kStartMs.
// uses-cert: stamp GOLD ACA2-4B45-4E46-EFB4
BtCommandChannel busyWith(BtCommandOwner owner)
{
    BtCommandChannel channel;
    channel.submit(owner, kStartMs);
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

// uses-cert: stamp GOLD 1324-0E19-1FBD-1FC9
TEST(BtCommandChannel, ASecondSubmitIsRejected)
{
    BtCommandChannel channel = busyWith(BtCommandOwner::Audio);
    channel.submit(BtCommandOwner::Ping, kStartMs + 1);
    EXPECT_EQ(channel.rejected(), 1);
    feed(channel, "OK");
    expectAnswer(channel, BtCommandOwner::Audio, BtAnswerOutcome::Ok);
}

// uses-cert: stamp GOLD B19F-676C-3C5B-C682
TEST(BtCommandChannel, ARejectedSubmitDoesNotRenewTheTime)
{
    BtCommandChannel channel = busyWith(BtCommandOwner::Audio);
    channel.submit(BtCommandOwner::Audio, kStartMs + 1);
    channel.tick(kStartMs + kBtCommandTimeoutMs);
    expectAnswer(channel, BtCommandOwner::Audio, BtAnswerOutcome::TimedOut);
}

// uses-cert: stamp GOLD CFDC-0EB8-A032-0E3E
TEST(BtCommandChannel, TimesOutExactlyAtItsTime)
{
    BtCommandChannel channel = busyWith(BtCommandOwner::Ping);
    channel.tick(kStartMs + kBtCommandTimeoutMs - 1);
    EXPECT_FALSE(channel.isIdle());
    EXPECT_FALSE(channel.answer().has_value());
    channel.tick(kStartMs + kBtCommandTimeoutMs);
    EXPECT_TRUE(channel.isIdle());
    expectAnswer(channel, BtCommandOwner::Ping, BtAnswerOutcome::TimedOut);
}

// uses-cert: stamp GOLD CF72-B312-9829-82DB
TEST(BtCommandChannel, TimesOutAcrossTheWrapOfTheTime)
{
    const std::uint32_t startMs =
        std::numeric_limits<std::uint32_t>::max() -
        bt1058_test::kWrapMarginMs;
    BtCommandChannel channel;
    channel.submit(BtCommandOwner::Settings, startMs);
    channel.tick(startMs + 1);
    channel.tick(startMs + kBtCommandTimeoutMs - 1);
    EXPECT_FALSE(channel.isIdle());
    channel.tick(startMs + kBtCommandTimeoutMs);
    expectAnswer(channel, BtCommandOwner::Settings,
                 BtAnswerOutcome::TimedOut);
}

// uses-cert: stamp GOLD 9415-EA39-54FC-5A53
TEST(BtCommandChannel, TickWhenIdleGivesNoAnswer)
{
    BtCommandChannel channel;
    channel.tick(kStartMs + kBtCommandTimeoutMs);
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

// uses-cert: stamp GOLD 268F-A278-F766-F625
TEST(BtCommandChannel, ResetDropsTheCommandAndKeepsTheCounters)
{
    BtCommandChannel channel;
    feed(channel, "OK");
    channel.submit(BtCommandOwner::Audio, kStartMs);
    channel.submit(BtCommandOwner::Audio, kStartMs);
    channel.reset();
    EXPECT_TRUE(channel.isIdle());
    channel.tick(kStartMs + kBtCommandTimeoutMs);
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

}  // namespace
