// uses-cert: stamp-file GOLD 8413-1258-18A7-139A
/// @file
/// Tests of the periodic query of the A2DP state of the BT1058.
#include <gtest/gtest.h>

#include <cstdint>
#include <string>

#include "bt1058/bt_channel_constants.hpp"
#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_session_constants.hpp"
#include "bt_session_rig.hpp"

namespace {

using boot::BtStatus;
using bt1058_test::at;
using bt1058::ModuleSignal;
using bt1058_test::kPing;
using bt1058_test::kPoll;
using bt1058_test::kStartMs;
using bt1058_test::kStepMs;
using bt1058_test::ModuleModel;
using bt1058_test::SessionFixture;

// uses-cert: stamp GOLD 17B9-CB02-7423-17B3
TEST_F(SessionFixture, A2dpIsAskedTwoSecondsAfterDoneAndThenEveryTwo)
{
    settle();
    const std::uint32_t period = bt1058::kBtA2dpPollPeriodMs;
    tickAt(kStartMs + period - 1);
    EXPECT_EQ(write(), "");
    tickAt(kStartMs + period);
    EXPECT_EQ(write(), kPoll);
    say("OK");
    tickAt(nowMs_ + bt1058::kBtPingPeriodMs);
    EXPECT_EQ(write(), kPing);
    say("OK");
    tickAt(kStartMs + period + period - 1);
    EXPECT_EQ(write(), "");
    tickAt(kStartMs + period + period);
    EXPECT_EQ(write(), kPoll);
}

// uses-cert: stamp GOLD C1A0-578F-9E1E-DADA
TEST_F(SessionFixture, A2dpIsNotAskedBeforeTheSettingsAreDone)
{
    ModuleModel model;
    tickAt(kStartMs);
    while (status() != BtStatus::Ready) {
        const std::string line = write();
        ASSERT_FALSE(line.empty());
        tickAt(nowMs_ + bt1058::kBtA2dpPollPeriodMs - kStepMs);
        answer(model, line);
    }
    EXPECT_EQ(count(kPoll), 0);
    tickAt(nowMs_ + bt1058::kBtA2dpPollPeriodMs);
    EXPECT_EQ(write(), bt1058_test::kPairOff);
    say("OK");
    EXPECT_EQ(write(), kPoll);
}

// uses-cert: stamp GOLD 12F1-0170-E948-D274
TEST_F(SessionFixture, RefusedSettingsAreNeverFollowedByAQuery)
{
    tickAt(kStartMs);
    identify();
    write();
    say("+MODCFG=1");
    say("OK");
    write();
    say("ERROR");
    ModuleModel model;
    converse(model, bt1058_test::kManySteps);
    EXPECT_EQ(count(kPoll), 0);
}

// uses-cert: stamp GOLD 0D14-B7B7-4681-FE81
TEST_F(SessionFixture, TheAnswerToTheQueryTellsTheA2dpState)
{
    reachPoll();
    say("+A2DPSTAT=4");
    say("OK");
    EXPECT_EQ(session_.features().tracker().state(),
              bt1058::A2dpState::Streaming);
}

// uses-cert: stamp GOLD 67D9-0534-98EF-2D69
TEST_F(SessionFixture, ACodeOutOfRangeLeavesTheA2dpState)
{
    reachPoll();
    say("+A2DPSTAT=3");
    say("OK");
    tickAt(nowMs_ + bt1058::kBtA2dpPollPeriodMs);
    ASSERT_EQ(write(), kPoll);
    say("+A2DPSTAT=7");
    say("OK");
    EXPECT_EQ(session_.features().tracker().state(),
              bt1058::A2dpState::Connected);
}

// uses-cert: stamp GOLD 3A87-737C-86E2-F21A
TEST_F(SessionFixture, NoQueryWhileAnotherCommandIsInFlight)
{
    reachPoll();
    say("OK");
    tickAt(nowMs_ + bt1058::kBtPingPeriodMs);
    ASSERT_EQ(write(), kPing);
    tickAt(nowMs_ + bt1058::kBtPingPeriodMs);
    EXPECT_FALSE(session_.nextLine(at(nowMs_)).has_value());
    say("OK");
    EXPECT_EQ(write(), kPoll);
}

// uses-cert: stamp GOLD 4511-DC44-6D2E-CE44
TEST_F(SessionFixture, ThePairingGoesBeforeTheQuery)
{
    settle();
    session_.openPairing(at(nowMs_));
    tickAt(kStartMs + bt1058::kBtA2dpPollPeriodMs);
    EXPECT_EQ(write(), "AT+PAIR=1\r\n");
    say("OK");
    EXPECT_EQ(write(), kPoll);
}

// uses-cert: stamp GOLD 6864-B5BF-582F-DAB7
TEST_F(SessionFixture, AnAnsweredQueryForgetsTheMissedOnes)
{
    reachPoll();
    for (std::uint32_t miss = 1; miss < bt1058::kBtPingMissesForLost;
         ++miss) {
        tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs);
        ASSERT_EQ(write(), kPoll);
    }
    say("OK");
    session_.consumeSignal();
    tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs);
    ASSERT_EQ(write(), kPoll);
    tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs);
    EXPECT_EQ(session_.moduleSignal(), ModuleSignal::Silent);
}

/// While the audio runs the module is asked once every 30 s and nothing
/// else is written.
// uses-cert: stamp GOLD A558-BDEC-817E-3F3C
TEST_F(SessionFixture, AStreamingModuleIsAskedOnceEveryThirtySeconds)
{
    reachPoll();
    say("+A2DPSTAT=4");
    say("OK");
    const std::uint32_t period = bt1058::kBtStreamingProbePeriodMs;
    for (std::uint32_t round = 0; round < 2; ++round) {
        const std::uint32_t asked = nowMs_;
        while (nowMs_ + kStepMs < asked + period) {
            tickAt(nowMs_ + kStepMs);
            ASSERT_EQ(write(), "") << nowMs_ - asked;
        }
        tickAt(asked + period);
        ASSERT_EQ(write(), kPoll);
        say("OK");
        EXPECT_EQ(write(), "");
    }
}

// uses-cert: stamp GOLD 651E-7635-C634-E792
TEST_F(SessionFixture, AnUnrequestedStandbyBringsBackTheUsualCadence)
{
    reachPoll();
    say("+A2DPSTAT=5");
    say("OK");
    tickAt(nowMs_ + bt1058_test::kMidStreamMs);
    ASSERT_EQ(write(), "");
    say("+A2DPSTAT=1");
    EXPECT_EQ(write(), kPoll);
    say("OK");
    tickAt(nowMs_ + bt1058::kBtPingPeriodMs);
    EXPECT_EQ(write(), kPing);
}

// uses-cert: stamp GOLD 412E-E014-28A1-B929
TEST_F(SessionFixture, AStreamingModuleGoneSilentIsLostAtTheUsualCadence)
{
    reachPoll();
    say("+A2DPSTAT=4");
    say("OK");
    session_.consumeSignal();
    tickAt(nowMs_ + bt1058::kBtStreamingProbePeriodMs);
    for (std::uint32_t miss = 0; miss < bt1058::kBtPingMissesForLost;
         ++miss) {
        ASSERT_EQ(write(), kPoll);
        EXPECT_EQ(session_.moduleSignal(), ModuleSignal::Silent);
        tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs);
    }
    EXPECT_EQ(session_.moduleSignal(), ModuleSignal::Lost);
}

// uses-cert: stamp GOLD DB3A-BB7A-A663-AB56
TEST_F(SessionFixture, ARestartIsAskedOnTimeEvenIfStreamingWasTold)
{
    ModuleModel model(bt1058_test::wrongSettings());
    reachRestart(model);
    say("+A2DPSTAT=4");
    tickAt(kStartMs + bt1058::kBtRestartSettleMs);
    EXPECT_EQ(write(), kPing);
}

}  // namespace
