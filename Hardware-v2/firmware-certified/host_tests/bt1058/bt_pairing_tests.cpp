// uses-cert: stamp-file GOLD 570A-621E-4FFC-CE9C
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
// uses-cert: stamp GOLD 1B2F-6AAE-AD2F-9604
void feed(A2dpTracker& tracker, std::string_view line)
{
    tracker.onEvent(bt1058::parseBtLine(line));
}

/// A window whose PairOn was asked at the time and written.
// uses-cert: stamp GOLD 597B-CF48-3DA2-80F6
BtPairingWindow openingAt(std::int64_t nowMs)
{
    BtPairingWindow window;
    window.open(at(nowMs));
    window.markSent();
    return window;
}

/// A window the module confirmed open.
// uses-cert: stamp GOLD 8850-49CD-4101-29A5
BtPairingWindow openedAt(std::int64_t nowMs)
{
    BtPairingWindow window = openingAt(nowMs);
    window.onAnswer(BtAnswerOutcome::Ok);
    return window;
}

/// Writes the pending line and gives it the outcome.
// uses-cert: stamp GOLD 4B25-2B2D-D1D8-5B31
void exchange(BtPairingWindow& window, BtAnswerOutcome outcome)
{
    window.markSent();
    window.onAnswer(outcome);
}

// uses-cert: stamp GOLD 340A-4167-15D7-0C1F
TEST(BtPairingWindow, StartsClosedWithNothingToSend)
{
    const BtPairingWindow window;
    EXPECT_EQ(window.state(), BtPairingState::Closed);
    EXPECT_EQ(window.pending(), std::nullopt);
    EXPECT_EQ(window.health(), PairingHealth::Ok);
}

// uses-cert: stamp GOLD E9A7-8B54-0A10-C4B5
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

// uses-cert: stamp GOLD 20AD-2922-0269-F6F9
TEST(BtPairingWindow, ARefusedPairOnCloses)
{
    BtPairingWindow window = openingAt(kStartMs);
    ASSERT_EQ(window.state(), BtPairingState::Opening);
    window.onAnswer(BtAnswerOutcome::Error);
    EXPECT_EQ(window.state(), BtPairingState::Closed);
    EXPECT_EQ(window.pending(), std::nullopt);
}

// uses-cert: stamp GOLD A975-82FC-E617-5A91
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

// uses-cert: stamp GOLD 1EF4-72F7-DD38-4401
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

// uses-cert: stamp GOLD 42A2-C35D-DF1C-E0E4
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

// uses-cert: stamp GOLD 8E71-591D-EA48-307B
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

// uses-cert: stamp GOLD CB0C-1BCF-5D85-530D
TEST(BtPairingWindow, ALaterOkOfPairOffCloses)
{
    BtPairingWindow window = openedAt(kStartMs);
    window.close();
    exchange(window, BtAnswerOutcome::TimedOut);
    exchange(window, BtAnswerOutcome::Ok);
    EXPECT_EQ(window.state(), BtPairingState::Closed);
}

// uses-cert: stamp GOLD 971E-5B67-889B-06EB
TEST(BtPairingWindow, TheAnswerOfAPairOnNoLongerWantedIsDropped)
{
    BtPairingWindow window = openingAt(kStartMs);
    window.close();
    EXPECT_EQ(window.pending(), std::nullopt);
    window.onAnswer(BtAnswerOutcome::Ok);
    EXPECT_EQ(window.state(), BtPairingState::Closing);
    EXPECT_EQ(window.pending(), BtAtCommand::PairOff);
}

// uses-cert: stamp GOLD 0124-37D8-142E-D698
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

// uses-cert: stamp GOLD 2768-E40C-6798-CF28
TEST(BtPairingWindow, CloseWhenClosedWantsNothing)
{
    BtPairingWindow window;
    window.close();
    EXPECT_EQ(window.state(), BtPairingState::Closed);
    EXPECT_EQ(window.pending(), std::nullopt);
}

// uses-cert: stamp GOLD DD3B-2503-2C78-AB1F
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

// uses-cert: stamp GOLD 59C4-252C-9416-D7CC
TEST(BtPairingWindow, TheClosingOfTheStartLeavesAnAskedWindowAlone)
{
    BtPairingWindow window;
    window.open(at(kStartMs));
    window.closeAtStart();
    EXPECT_EQ(window.state(), BtPairingState::Opening);
}

// uses-cert: stamp GOLD 6833-CAF4-2699-2EA3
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

// uses-cert: stamp GOLD F763-EB99-662B-F519
TEST(BtPairingWindow, ForgetClosesWithNothingToSend)
{
    BtPairingWindow window = openingAt(kStartMs);
    window.forget();
    EXPECT_EQ(window.state(), BtPairingState::Closed);
    EXPECT_EQ(window.pending(), std::nullopt);
    window.open(at(kStartMs));
    EXPECT_EQ(window.pending(), BtAtCommand::PairOn);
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

// uses-cert: stamp GOLD 25CF-BB63-DD36-1C8D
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
