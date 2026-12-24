// uses-cert: stamp-file GOLD A02A-15D1-EE15-E165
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
#include "bt_instants.hpp"
#include "bt_test_constants.hpp"

namespace {

using bt1058::A2dpState;
using bt1058::A2dpTracker;
using bt1058::AudioRequest;
using bt1058::BtAnswerOutcome;
using bt1058::BtAtCommand;
using bt1058::BtPairingState;
using bt1058::BtPairingWindow;
using bt1058::kBtPairAttempts;
using bt1058::PairingHealth;
using bt1058::kBtPairWindowMs;
using bt1058_test::at;
using bt1058_test::kStartMs;

/// Gives the tracker the event of one line of the module.
// uses-cert: stamp GOLD FAE5-9837-7B5A-089E
void feed(A2dpTracker& tracker, std::string_view line)
{
    tracker.onEvent(bt1058::parseBtLine(line));
}

/// A window whose PairOn was asked at the time and written.
// uses-cert: stamp GOLD 8846-87B4-0291-F5FB
BtPairingWindow openingAt(std::int64_t nowMs)
{
    BtPairingWindow window;
    window.open(at(nowMs));
    window.markSent();
    return window;
}

/// A window the module confirmed open.
// uses-cert: stamp GOLD C902-3411-77A0-335D
BtPairingWindow openedAt(std::int64_t nowMs)
{
    BtPairingWindow window = openingAt(nowMs);
    window.onAnswer(BtAnswerOutcome::Ok);
    return window;
}

/// Writes the pending line and gives it the outcome.
// uses-cert: stamp GOLD 5995-B9B1-1E81-6BB1
void exchange(BtPairingWindow& window, BtAnswerOutcome outcome)
{
    window.markSent();
    window.onAnswer(outcome);
}

// uses-cert: stamp GOLD 1076-52F1-1E15-10B4
TEST(BtPairingWindow, StartsClosedWithNothingToSend)
{
    const BtPairingWindow window;
    EXPECT_EQ(window.state(), BtPairingState::Closed);
    EXPECT_EQ(window.pending(), std::nullopt);
    EXPECT_EQ(window.health(), PairingHealth::Ok);
}

// uses-cert: stamp GOLD 16DF-E013-DD05-4234
TEST(BtPairingWindow, IsOpeningUntilTheModuleSaysOk)
{
    BtPairingWindow window;
    window.open(at(kStartMs));
    EXPECT_EQ(window.state(), BtPairingState::Opening);
    EXPECT_EQ(window.pending(), BtAtCommand::PairOn);
    window.markSent();
    EXPECT_EQ(window.pending(), std::nullopt);
    EXPECT_EQ(window.state(), BtPairingState::Opening);
    window.onAnswer(BtAnswerOutcome::Ok);
    EXPECT_EQ(window.state(), BtPairingState::Open);
    EXPECT_EQ(window.pending(), std::nullopt);
}

// uses-cert: stamp GOLD A63B-1664-4CA4-FFE8
TEST(BtPairingWindow, ARefusedPairOnCloses)
{
    BtPairingWindow window = openingAt(kStartMs);
    ASSERT_EQ(window.state(), BtPairingState::Opening);
    window.onAnswer(BtAnswerOutcome::Error);
    EXPECT_EQ(window.state(), BtPairingState::Closed);
    EXPECT_EQ(window.pending(), std::nullopt);
}

// uses-cert: stamp GOLD 648A-1801-431A-8C08
TEST(BtPairingWindow, AnUnansweredPairOnIsRetriedThenTakenBack)
{
    BtPairingWindow window = openingAt(kStartMs);
    window.onAnswer(BtAnswerOutcome::TimedOut);
    for (std::uint32_t miss = 1; miss < kBtPairAttempts; ++miss) {
        EXPECT_EQ(window.state(), BtPairingState::Opening);
        EXPECT_EQ(window.pending(), BtAtCommand::PairOn);
        exchange(window, BtAnswerOutcome::TimedOut);
    }
    EXPECT_EQ(window.state(), BtPairingState::Closing);
    EXPECT_EQ(window.pending(), BtAtCommand::PairOff);
    EXPECT_EQ(window.health(), PairingHealth::Ok);
}

// uses-cert: stamp GOLD E085-61E1-11BE-16DB
TEST(BtPairingWindow, ExpiresExactlyAfterItsTime)
{
    BtPairingWindow window = openedAt(kStartMs);
    window.tick(at(kStartMs + kBtPairWindowMs - 1));
    EXPECT_EQ(window.state(), BtPairingState::Open);
    window.tick(at(kStartMs + kBtPairWindowMs));
    EXPECT_EQ(window.state(), BtPairingState::Closing);
    EXPECT_EQ(window.pending(), BtAtCommand::PairOff);
    exchange(window, BtAnswerOutcome::Ok);
    EXPECT_EQ(window.state(), BtPairingState::Closed);
    EXPECT_EQ(window.pending(), std::nullopt);
}

// uses-cert: stamp GOLD 32B4-28B4-F19E-397B
TEST(BtPairingWindow, OpenAgainRenewsTheTimeWithNothingToSend)
{
    BtPairingWindow window = openedAt(kStartMs);
    const std::uint32_t againMs = kStartMs + kBtPairWindowMs / 2;
    window.open(at(againMs));
    EXPECT_EQ(window.state(), BtPairingState::Open);
    EXPECT_EQ(window.pending(), std::nullopt);
    window.tick(at(againMs + kBtPairWindowMs - 1));
    EXPECT_EQ(window.state(), BtPairingState::Open);
    window.tick(at(againMs + kBtPairWindowMs));
    EXPECT_EQ(window.state(), BtPairingState::Closing);
}

// uses-cert: stamp GOLD 337B-037B-2573-ED3D
TEST(BtPairingWindow, PairOffIsRetriedUntilTheAttemptsAreSpent)
{
    BtPairingWindow window = openedAt(kStartMs);
    window.close();
    for (std::uint32_t miss = 1; miss < kBtPairAttempts; ++miss) {
        exchange(window, BtAnswerOutcome::TimedOut);
        EXPECT_EQ(window.pending(), BtAtCommand::PairOff);
        EXPECT_EQ(window.health(), PairingHealth::Ok);
    }
    exchange(window, BtAnswerOutcome::Error);
    EXPECT_EQ(window.health(), PairingHealth::Stuck);
    EXPECT_EQ(window.state(), BtPairingState::Closing);
    EXPECT_EQ(window.pending(), std::nullopt);
    window.forget();
    EXPECT_EQ(window.health(), PairingHealth::Ok);
}

// uses-cert: stamp GOLD DA4F-1A50-0DE9-AB23
TEST(BtPairingWindow, ALaterOkOfPairOffCloses)
{
    BtPairingWindow window = openedAt(kStartMs);
    window.close();
    exchange(window, BtAnswerOutcome::TimedOut);
    exchange(window, BtAnswerOutcome::Ok);
    EXPECT_EQ(window.state(), BtPairingState::Closed);
}

// uses-cert: stamp GOLD C4AD-10D0-1296-2B8B
TEST(BtPairingWindow, TheAnswerOfAPairOnNoLongerWantedIsDropped)
{
    BtPairingWindow window = openingAt(kStartMs);
    window.close();
    EXPECT_EQ(window.pending(), std::nullopt);
    window.onAnswer(BtAnswerOutcome::Ok);
    EXPECT_EQ(window.state(), BtPairingState::Closing);
    EXPECT_EQ(window.pending(), BtAtCommand::PairOff);
}

// uses-cert: stamp GOLD 81CC-107E-B7AF-B888
TEST(BtPairingWindow, OpenWhilePairOffIsAwaitedSendsPairOnAfterIt)
{
    BtPairingWindow window = openedAt(kStartMs);
    window.close();
    window.markSent();
    window.open(at(kStartMs));
    window.onAnswer(BtAnswerOutcome::Ok);
    EXPECT_EQ(window.state(), BtPairingState::Opening);
    EXPECT_EQ(window.pending(), BtAtCommand::PairOn);
}

// uses-cert: stamp GOLD BEDD-8EE5-1249-453F
TEST(BtPairingWindow, CloseWhenClosedWantsNothing)
{
    BtPairingWindow window;
    window.close();
    EXPECT_EQ(window.state(), BtPairingState::Closed);
    EXPECT_EQ(window.pending(), std::nullopt);
}

// uses-cert: stamp GOLD E441-B4EA-803B-D1E0
TEST(BtPairingWindow, ClosesAtStartOnlyOnceUntilForgotten)
{
    BtPairingWindow window;
    window.closeAtStart();
    EXPECT_EQ(window.pending(), BtAtCommand::PairOff);
    exchange(window, BtAnswerOutcome::Ok);
    window.closeAtStart();
    EXPECT_EQ(window.state(), BtPairingState::Closed);
    window.forget();
    window.closeAtStart();
    EXPECT_EQ(window.state(), BtPairingState::Closing);
}

// uses-cert: stamp GOLD 2FA0-3202-56CB-6BC7
TEST(BtPairingWindow, TheClosingOfTheStartLeavesAnAskedWindowAlone)
{
    BtPairingWindow window;
    window.open(at(kStartMs));
    window.closeAtStart();
    EXPECT_EQ(window.state(), BtPairingState::Opening);
}

// uses-cert: stamp GOLD 2EFB-C845-5850-9703
TEST(BtPairingWindow, CountsAcrossTheWrapOfTheTime)
{
    const std::int64_t startMs =
        std::numeric_limits<std::uint32_t>::max() -
        bt1058_test::kWrapMarginMs;
    BtPairingWindow window = openedAt(startMs);
    window.tick(at(startMs + kBtPairWindowMs - 1));
    EXPECT_EQ(window.state(), BtPairingState::Open);
    window.tick(at(startMs + kBtPairWindowMs));
    EXPECT_EQ(window.state(), BtPairingState::Closing);
}

// uses-cert: stamp GOLD FC5C-F068-4188-079E
TEST(BtPairingWindow, ForgetClosesWithNothingToSend)
{
    BtPairingWindow window = openingAt(kStartMs);
    window.forget();
    EXPECT_EQ(window.state(), BtPairingState::Closed);
    EXPECT_EQ(window.pending(), std::nullopt);
    window.open(at(kStartMs));
    EXPECT_EQ(window.pending(), BtAtCommand::PairOn);
}

// uses-cert: stamp GOLD AE38-0B4B-602D-AD3B
TEST(A2dpTracker, StartsUnknownWithNoRequest)
{
    const A2dpTracker tracker;
    EXPECT_EQ(tracker.state(), A2dpState::Unknown);
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::None);
    EXPECT_FALSE(tracker.canStartAudio());
}

/// One state line, the state it means and whether audio may be asked.
// uses-cert: stamp GOLD BBC6-55D0-FEAE-506D
struct StateCase {
    /// Line of the module.
    std::string_view line;
    /// State it means.
    A2dpState state;
    /// Whether audio may be asked in it.
    bool canStart;
};

// uses-cert: stamp GOLD 5A4C-F69E-E0BE-797D
TEST(A2dpTracker, FollowsEveryStateOfTheModule)
{
    const auto cases = std::to_array<StateCase>({
        {"+A2DPSTAT=0", A2dpState::Unsupported, false},
        {"+A2DPSTAT=1", A2dpState::Standby, false},
        {"+A2DPSTAT=2", A2dpState::Connecting, false},
        {"+A2DPSTAT=3", A2dpState::Connected, true},
        {"+A2DPSTAT=4", A2dpState::Streaming, false},
        {"+A2DPSTAT=5", A2dpState::Streaming, false},
    });
    A2dpTracker tracker;
    for (const StateCase& one : cases) {
        feed(tracker, one.line);
        EXPECT_EQ(tracker.state(), one.state) << one.line;
        EXPECT_EQ(tracker.canStartAudio(), one.canStart) << one.line;
    }
}

// uses-cert: stamp GOLD 16DC-2982-A951-1E4F
TEST(A2dpTracker, IgnoresAStateNumberOutOfRange)
{
    A2dpTracker tracker;
    tracker.onEvent({bt1058::BtEventKind::A2dpStatus, "", "",
                     bt1058_test::kBeyondA2dpState});
    EXPECT_EQ(tracker.state(), A2dpState::Unknown);
}

// uses-cert: stamp GOLD 46A1-E8D0-4085-B5CF
TEST(A2dpTracker, AnAnswerWithoutRequestDoesNothing)
{
    A2dpTracker tracker;
    tracker.onAudioAnswer(BtAnswerOutcome::Ok);
    tracker.onAudioAnswer(BtAnswerOutcome::Error);
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::None);
    EXPECT_EQ(tracker.state(), A2dpState::Unknown);
}

// uses-cert: stamp GOLD C380-84CA-2429-B8C5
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

// uses-cert: stamp GOLD EE9F-0EF9-9B10-9B38
TEST(A2dpTracker, ErrorRefusesThePendingRequest)
{
    A2dpTracker tracker;
    tracker.requestAudio();
    tracker.onAudioAnswer(BtAnswerOutcome::Error);
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::Refused);
    tracker.onAudioAnswer(BtAnswerOutcome::Ok);
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::Refused);
}

// uses-cert: stamp GOLD C976-F34E-8E81-0C79
TEST(A2dpTracker, NoAnswerInTimeRefusesThePendingRequest)
{
    A2dpTracker tracker;
    tracker.requestAudio();
    tracker.onAudioAnswer(BtAnswerOutcome::TimedOut);
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::Refused);
}

// uses-cert: stamp GOLD 6F29-BAE2-4897-B8E3
TEST(A2dpTracker, AnOkOfTheLinesDoesNotAnswerTheRequest)
{
    A2dpTracker tracker;
    tracker.requestAudio();
    feed(tracker, "OK");
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::Pending);
    feed(tracker, "ERROR");
    EXPECT_EQ(tracker.audioRequest(), AudioRequest::Pending);
}

// uses-cert: stamp GOLD 1075-F3B7-BB9D-80C7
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

// uses-cert: stamp GOLD 851C-6005-C3AA-0E4D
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

// uses-cert: stamp GOLD 6C38-F1CB-5BF0-0A2F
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
