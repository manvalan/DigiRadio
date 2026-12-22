// uses-cert: stamp-file GOLD 1C88-4E77-A7CF-39F3
/// @file
/// Tests of the pairing window and of the A2DP tracker of the BT1058.
#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <limits>
#include <optional>
#include <string_view>

#include "bt1058/a2dp_tracker.hpp"
#include "bt1058/bt_at_line.hpp"
#include "bt1058/bt_command_channel.hpp"
#include "bt1058/bt_event.hpp"
#include "bt1058/bt_pairing_constants.hpp"
#include "bt1058/bt_pairing_window.hpp"
#include "bt_test_constants.hpp"

namespace {

using bt1058::A2dpState;
using bt1058::A2dpTracker;
using bt1058::AudioRequest;
using bt1058::BtAnswerOutcome;
using bt1058::BtAtCommand;
using bt1058::BtPairingWindow;
using bt1058::kBtPairWindowMs;
using bt1058_test::kStartMs;

/// Gives the tracker the event of one line of the module.
// uses-cert: stamp GOLD 1B2F-6AAE-AD2F-9604
void feed(A2dpTracker& tracker, std::string_view line)
{
    tracker.onEvent(bt1058::parseBtLine(line));
}

/// A window opened at the time, with PairOn already sent.
// uses-cert: stamp GOLD 9465-39AD-8B77-6A86
BtPairingWindow openedAt(std::uint32_t nowMs)
{
    BtPairingWindow window;
    window.open(nowMs);
    window.markSent();
    return window;
}

// uses-cert: stamp GOLD 8320-C0A5-B3A2-FF2A
TEST(BtPairingWindow, StartsClosedWithNothingToSend)
{
    const BtPairingWindow window;
    EXPECT_FALSE(window.isOpen());
    EXPECT_EQ(window.pending(), std::nullopt);
}

// uses-cert: stamp GOLD 4815-5B2C-780F-1DF5
TEST(BtPairingWindow, OpenWantsPairOnUntilSent)
{
    BtPairingWindow window;
    window.open(kStartMs);
    EXPECT_TRUE(window.isOpen());
    EXPECT_EQ(window.pending(), BtAtCommand::PairOn);
    window.markSent();
    EXPECT_EQ(window.pending(), std::nullopt);
    EXPECT_TRUE(window.isOpen());
}

// uses-cert: stamp GOLD 57AC-BCFE-55C0-9B50
TEST(BtPairingWindow, ExpiresExactlyAfterItsTime)
{
    BtPairingWindow window = openedAt(kStartMs);
    window.tick(kStartMs + kBtPairWindowMs - 1);
    EXPECT_TRUE(window.isOpen());
    EXPECT_EQ(window.pending(), std::nullopt);
    window.tick(kStartMs + kBtPairWindowMs);
    EXPECT_FALSE(window.isOpen());
    EXPECT_EQ(window.pending(), BtAtCommand::PairOff);
}

// uses-cert: stamp GOLD 1483-FB2F-2491-F56F
TEST(BtPairingWindow, OpenAgainRenewsTheTime)
{
    BtPairingWindow window = openedAt(kStartMs);
    const std::uint32_t againMs = kStartMs + kBtPairWindowMs / 2;
    window.open(againMs);
    EXPECT_EQ(window.pending(), BtAtCommand::PairOn);
    window.tick(againMs + kBtPairWindowMs - 1);
    EXPECT_TRUE(window.isOpen());
    window.tick(againMs + kBtPairWindowMs);
    EXPECT_FALSE(window.isOpen());
}

// uses-cert: stamp GOLD 266B-8E85-C593-CE78
TEST(BtPairingWindow, CloseWhenOpenWantsPairOff)
{
    BtPairingWindow window = openedAt(kStartMs);
    window.close();
    EXPECT_FALSE(window.isOpen());
    EXPECT_EQ(window.pending(), BtAtCommand::PairOff);
}

// uses-cert: stamp GOLD 8550-AC8B-F615-4BF2
TEST(BtPairingWindow, CloseBeforePairOnWasSentWantsPairOff)
{
    BtPairingWindow window;
    window.open(kStartMs);
    window.close();
    EXPECT_EQ(window.pending(), BtAtCommand::PairOff);
}

// uses-cert: stamp GOLD 76CB-FF5C-39F7-0D61
TEST(BtPairingWindow, CloseWhenClosedWantsNothing)
{
    BtPairingWindow window;
    window.close();
    EXPECT_EQ(window.pending(), std::nullopt);
}

// uses-cert: stamp GOLD 48F9-8A3B-0BDE-7C07
TEST(BtPairingWindow, CloseTwiceKeepsThePairOffToSend)
{
    BtPairingWindow window = openedAt(kStartMs);
    window.close();
    window.close();
    EXPECT_EQ(window.pending(), BtAtCommand::PairOff);
}

// uses-cert: stamp GOLD 1EC9-46E5-2EFA-3843
TEST(BtPairingWindow, CountsAcrossTheWrapOfTheTime)
{
    const std::uint32_t startMs =
        std::numeric_limits<std::uint32_t>::max() -
        bt1058_test::kWrapMarginMs;
    BtPairingWindow window = openedAt(startMs);
    window.tick(startMs + kBtPairWindowMs - 1);
    EXPECT_TRUE(window.isOpen());
    window.tick(startMs + kBtPairWindowMs);
    EXPECT_FALSE(window.isOpen());
    EXPECT_EQ(window.pending(), BtAtCommand::PairOff);
}

// uses-cert: stamp GOLD 4DAD-A113-5B0B-C8A1
TEST(BtPairingWindow, TickOnClosedWindowDoesNothing)
{
    BtPairingWindow window;
    window.tick(kStartMs + kBtPairWindowMs);
    EXPECT_FALSE(window.isOpen());
    EXPECT_EQ(window.pending(), std::nullopt);
}

// uses-cert: stamp GOLD 0C4B-4F7E-C92F-C174
TEST(BtPairingWindow, ForgetClosesWithNothingToSend)
{
    BtPairingWindow window;
    window.open(kStartMs);
    window.forget();
    EXPECT_FALSE(window.isOpen());
    EXPECT_EQ(window.pending(), std::nullopt);
}

// uses-cert: stamp GOLD 77E9-5EF2-BD91-874B
TEST(BtPairingWindow, ForgetDropsAPendingPairOff)
{
    BtPairingWindow window = openedAt(kStartMs);
    window.close();
    window.forget();
    EXPECT_EQ(window.pending(), std::nullopt);
}

// uses-cert: stamp GOLD 0960-E49B-DD93-65B8
TEST(A2dpTracker, StartsUnknownWithNoRequest)
{
    const A2dpTracker tracker;
    EXPECT_EQ(tracker.state(), A2dpState::Unknown);
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::None);
    EXPECT_FALSE(tracker.canStartAudio());
}

/// One state line, the state it means and whether audio may be asked.
// uses-cert: stamp GOLD FEC1-38D3-13DF-8D7A
struct StateCase {
    /// Line of the module.
    std::string_view line;
    /// State it means.
    A2dpState state;
    /// Whether audio may be asked in it.
    bool canStart;
};

// uses-cert: stamp GOLD AC9A-C3FF-E515-9E26
TEST(A2dpTracker, FollowsEveryStateOfTheModule)
{
    const auto cases = std::to_array<StateCase>({
        {"+A2DPSTAT=0", A2dpState::Unsupported, false},
        {"+A2DPSTAT=1", A2dpState::Standby, false},
        {"+A2DPSTAT=2", A2dpState::Connecting, false},
        {"+A2DPSTAT=3", A2dpState::Connected, true},
        {"+A2DPSTAT=4", A2dpState::Streaming, false},
        {"+A2DPSTAT=5", A2dpState::Paused, true},
    });
    A2dpTracker tracker;
    for (const StateCase& one : cases) {
        feed(tracker, one.line);
        EXPECT_EQ(tracker.state(), one.state) << one.line;
        EXPECT_EQ(tracker.canStartAudio(), one.canStart) << one.line;
    }
}

// uses-cert: stamp GOLD 6C42-D9B6-2160-F527
TEST(A2dpTracker, IgnoresAStateNumberOutOfRange)
{
    A2dpTracker tracker;
    tracker.onEvent({bt1058::BtEventKind::A2dpStatus, "", "",
                     bt1058_test::kBeyondA2dpState});
    EXPECT_EQ(tracker.state(), A2dpState::Unknown);
}

// uses-cert: stamp GOLD 95CD-0584-4D64-E16A
TEST(A2dpTracker, AnAnswerWithoutRequestDoesNothing)
{
    A2dpTracker tracker;
    tracker.onAudioAnswer(BtAnswerOutcome::Ok);
    tracker.onAudioAnswer(BtAnswerOutcome::Error);
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::None);
    EXPECT_EQ(tracker.state(), A2dpState::Unknown);
}

// uses-cert: stamp GOLD 4C0A-D931-E593-60B3
TEST(A2dpTracker, OkAcceptsThePendingRequest)
{
    A2dpTracker tracker;
    tracker.requestAudio();
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::Pending);
    tracker.onAudioAnswer(BtAnswerOutcome::Ok);
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::Accepted);
    tracker.onAudioAnswer(BtAnswerOutcome::Error);
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::Accepted);
    EXPECT_EQ(tracker.state(), A2dpState::Unknown);
}

// uses-cert: stamp GOLD 3DF4-AA77-961F-5F41
TEST(A2dpTracker, ErrorRefusesThePendingRequest)
{
    A2dpTracker tracker;
    tracker.requestAudio();
    tracker.onAudioAnswer(BtAnswerOutcome::Error);
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::Refused);
    tracker.onAudioAnswer(BtAnswerOutcome::Ok);
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::Refused);
}

// uses-cert: stamp GOLD 85C1-9681-549E-B10E
TEST(A2dpTracker, NoAnswerInTimeRefusesThePendingRequest)
{
    A2dpTracker tracker;
    tracker.requestAudio();
    tracker.onAudioAnswer(BtAnswerOutcome::TimedOut);
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::Refused);
}

// uses-cert: stamp GOLD D912-43C0-6556-1B19
TEST(A2dpTracker, AnOkOfTheLinesDoesNotAnswerTheRequest)
{
    A2dpTracker tracker;
    tracker.requestAudio();
    feed(tracker, "OK");
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::Pending);
    feed(tracker, "ERROR");
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::Pending);
}

// uses-cert: stamp GOLD C5D3-6F66-97EA-EB89
TEST(A2dpTracker, ForgettingTheModuleClearsStateAndRequest)
{
    A2dpTracker tracker;
    feed(tracker, "+A2DPSTAT=3");
    tracker.requestAudio();
    tracker.forgetModule();
    EXPECT_EQ(tracker.state(), A2dpState::Unknown);
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::None);
    EXPECT_FALSE(tracker.canStartAudio());
}

// uses-cert: stamp GOLD 5C58-6F23-A9A9-C888
TEST(A2dpTracker, OtherEventsLeaveTheRequestPending)
{
    A2dpTracker tracker;
    tracker.requestAudio();
    for (const std::string_view line :
         {"+A2DPAUDIO=1", "+VER=1", "+PAIR=1", "+DEVSTAT=1", "noise"}) {
        feed(tracker, line);
        EXPECT_EQ(tracker.audioRequest(), AudioRequest::Pending) << line;
    }
}

// uses-cert: stamp GOLD 4D91-5C96-FD84-55B4
TEST(A2dpTracker, StateLineDoesNotAnswerTheRequest)
{
    A2dpTracker tracker;
    tracker.requestAudio();
    feed(tracker, "+A2DPSTAT=4");
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::Pending);
    EXPECT_EQ(tracker.state(), A2dpState::Streaming);
    tracker.onAudioAnswer(BtAnswerOutcome::Ok);
    feed(tracker, "+A2DPSTAT=4");
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::Accepted);
}

}  // namespace
