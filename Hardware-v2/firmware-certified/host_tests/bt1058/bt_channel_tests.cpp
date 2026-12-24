// uses-cert: stamp-file GOLD E2A4-151A-0362-3AED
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
// uses-cert: stamp GOLD B28B-C67B-7783-0451
void feed(BtCommandChannel& channel, std::string_view line)
{
    channel.onEvent(bt1058::parseBtLine(line));
}

/// A channel with a command of the owner written at kStartMs.
// uses-cert: stamp GOLD 5959-3A27-4DFC-9471
BtCommandChannel busyWith(BtCommandOwner owner)
{
    BtCommandChannel channel;
    channel.submit(owner, at(kStartMs));
    return channel;
}

/// Checks the answer of the channel.
// uses-cert: stamp GOLD C91C-F111-D6C4-98F6
void expectAnswer(const BtCommandChannel& channel, BtCommandOwner owner,
                  BtAnswerOutcome outcome)
{
    ASSERT_TRUE(channel.answer().has_value());
    EXPECT_EQ(channel.answer()->owner, owner);
    EXPECT_EQ(channel.answer()->outcome, outcome);
}

// uses-cert: stamp GOLD 5BC5-80E5-BFF4-D32E
TEST(BtCommandChannel, StartsIdleWithNoAnswer)
{
    const BtCommandChannel channel;
    EXPECT_TRUE(channel.isIdle());
    EXPECT_FALSE(channel.answer().has_value());
    EXPECT_EQ(channel.rejected(), 0);
    EXPECT_EQ(channel.unexpected(), 0);
}

// uses-cert: stamp GOLD A6B5-B349-DAFC-9A89
TEST(BtCommandChannel, OkEndsTheCommandOfItsOwner)
{
    BtCommandChannel channel = busyWith(BtCommandOwner::Pairing);
    EXPECT_FALSE(channel.isIdle());
    feed(channel, "OK");
    EXPECT_TRUE(channel.isIdle());
    expectAnswer(channel, BtCommandOwner::Pairing, BtAnswerOutcome::Ok);
}

// uses-cert: stamp GOLD EFF0-AB85-0588-F330
TEST(BtCommandChannel, ErrorEndsTheCommandOfItsOwner)
{
    BtCommandChannel channel = busyWith(BtCommandOwner::Settings);
    feed(channel, "ERROR");
    EXPECT_TRUE(channel.isIdle());
    expectAnswer(channel, BtCommandOwner::Settings, BtAnswerOutcome::Error);
}

// uses-cert: stamp GOLD 2649-37EC-8F62-8EFA
TEST(BtCommandChannel, AConsumedAnswerIsGone)
{
    BtCommandChannel channel = busyWith(BtCommandOwner::Ping);
    feed(channel, "OK");
    channel.consumeAnswer();
    EXPECT_FALSE(channel.answer().has_value());
}

// uses-cert: stamp GOLD 750A-A13B-67C8-65C2
TEST(BtCommandChannel, ASecondSubmitIsRejected)
{
    BtCommandChannel channel = busyWith(BtCommandOwner::Audio);
    channel.submit(BtCommandOwner::Ping, at(kStartMs + 1));
    EXPECT_EQ(channel.rejected(), 1);
    feed(channel, "OK");
    expectAnswer(channel, BtCommandOwner::Audio, BtAnswerOutcome::Ok);
}

// uses-cert: stamp GOLD A9DB-9591-D268-A993
TEST(BtCommandChannel, ARejectedSubmitDoesNotRenewTheTime)
{
    BtCommandChannel channel = busyWith(BtCommandOwner::Audio);
    channel.submit(BtCommandOwner::Audio, at(kStartMs + 1));
    channel.tick(at(kStartMs + kBtCommandTimeoutMs));
    expectAnswer(channel, BtCommandOwner::Audio, BtAnswerOutcome::TimedOut);
}

// uses-cert: stamp GOLD 0A52-E337-42D5-5553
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

// uses-cert: stamp GOLD 30ED-DFC7-CBB3-69B2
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

// uses-cert: stamp GOLD F793-116A-3E5F-774A
TEST(BtCommandChannel, TickWhenIdleGivesNoAnswer)
{
    BtCommandChannel channel;
    channel.tick(at(kStartMs + kBtCommandTimeoutMs));
    EXPECT_FALSE(channel.answer().has_value());
}

// uses-cert: stamp GOLD 731D-FAB5-E174-8D3F
TEST(BtCommandChannel, AnOkNotAwaitedIsCountedAndIgnored)
{
    BtCommandChannel channel;
    feed(channel, "OK");
    feed(channel, "ERROR");
    EXPECT_EQ(channel.unexpected(), 2);
    EXPECT_FALSE(channel.answer().has_value());
    EXPECT_TRUE(channel.isIdle());
}

// uses-cert: stamp GOLD 198C-F489-813F-16DB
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

// uses-cert: stamp GOLD A989-B8EF-F0EB-A044
TEST(BtCommandChannel, ResetDropsTheAnswer)
{
    BtCommandChannel channel = busyWith(BtCommandOwner::Ping);
    feed(channel, "OK");
    channel.reset();
    EXPECT_FALSE(channel.answer().has_value());
}

// uses-cert: stamp GOLD 12F9-DF27-8C34-84D4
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

// uses-cert: stamp GOLD 6040-D9CE-0792-EAE9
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
