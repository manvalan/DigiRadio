// uses-cert: stamp-file GOLD BA78-28F8-DA40-C5C8
/// @file
/// Tests of the conversation with a powered BT1058.
#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <string_view>

#include "bt1058/bt_channel_constants.hpp"
#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_module_session.hpp"
#include "bt1058/bt_session_constants.hpp"
#include "bt1058/bt_pairing_constants.hpp"
#include "bt_session_rig.hpp"

namespace {

using boot::BtStatus;
using bt1058_test::at;
using bt1058::BtPhase;
using bt1058::ModuleSignal;
using bt1058_test::kStartMs;
using bt1058_test::kStepMs;
using bt1058_test::Memory;
using bt1058_test::kModeGet;
using bt1058_test::kVersionGet;
using bt1058_test::kPing;
using bt1058_test::kPoll;
using bt1058_test::kReboot;
using bt1058_test::ModuleModel;
using bt1058_test::SessionFixture;

// uses-cert: stamp GOLD 985B-5BE0-09A4-BB19
TEST_F(SessionFixture, StatusFollowsThePhase)
{
    EXPECT_EQ(session_.status(BtPhase::Off), BtStatus::AnalogOff);
    EXPECT_EQ(session_.status(BtPhase::ResetLow), BtStatus::Resetting);
    EXPECT_EQ(session_.status(BtPhase::WaitingModule),
              BtStatus::WaitingModule);
    EXPECT_EQ(session_.status(BtPhase::NoAnswer), BtStatus::NoAnswer);
    tickAt(kStartMs);
    EXPECT_EQ(status(), BtStatus::Configuring);
}

// uses-cert: stamp GOLD F639-BCD1-F20F-EBD1
TEST_F(SessionFixture, NothingIsWrittenBeforeTheFirstPingTime)
{
    session_.openPairing(at(kStartMs));
    for (const BtPhase phase : {BtPhase::Off, BtPhase::ResetLow,
                                BtPhase::WaitingModule, BtPhase::NoAnswer}) {
        tickAt(kStartMs, phase);
        EXPECT_FALSE(session_.nextLine(at(nowMs_)).has_value());
    }
}

// uses-cert: stamp GOLD 75B2-7B14-0188-BC9C
TEST_F(SessionFixture, OkOrBannerIsHeardUntilConsumed)
{
    for (const std::string_view line : {"OK", "+VER=1"}) {
        EXPECT_EQ(session_.moduleSignal(), ModuleSignal::Silent);
        say(line);
        EXPECT_EQ(session_.moduleSignal(), ModuleSignal::Heard);
        session_.consumeSignal();
    }
    say("ERROR");
    EXPECT_EQ(session_.moduleSignal(), ModuleSignal::Silent);
}

// uses-cert: stamp GOLD 6B21-AF8C-F748-D05B
TEST_F(SessionFixture, ReadyAsksTheVersionThenTheMode)
{
    tickAt(kStartMs);
    identify();
    EXPECT_EQ(write(), kModeGet);
}

// uses-cert: stamp GOLD 48A4-DA78-1A57-8733
TEST_F(SessionFixture, RightSettingsAreOnlyRead)
{
    ModuleModel model;
    converse(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(status(), BtStatus::Ready);
    EXPECT_EQ(count(kReboot), 0);
    EXPECT_EQ(count("AT+MODCFG=1\r\n"), 0);
}

// uses-cert: stamp GOLD E93D-2757-70B4-A4B2
TEST_F(SessionFixture, WrongSettingsAreWrittenWithOneReboot)
{
    ModuleModel model(bt1058_test::wrongSettings());
    converse(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(status(), BtStatus::Ready);
    EXPECT_EQ(count("AT+MODCFG=1\r\n"), 1);
    EXPECT_EQ(count(kReboot), 1);
}

// uses-cert: stamp GOLD CF3E-F483-3352-BB8D
TEST_F(SessionFixture, SettingsLostByTheRebootNeverRebootAgain)
{
    ModuleModel model(bt1058_test::wrongSettings(), Memory::Forgets);
    converse(model, bt1058_test::kManySteps);
    EXPECT_EQ(status(), BtStatus::SettingsNotPersisted);
    EXPECT_EQ(count(kReboot), 1);
}

// uses-cert: stamp GOLD EF26-C3E3-C8C9-7FFB
TEST_F(SessionFixture, ARefusalStaysAndIsNotRetried)
{
    tickAt(kStartMs);
    identify();
    write();
    say("+MODCFG=1");
    say("OK");
    write();
    say("ERROR");
    EXPECT_EQ(status(), BtStatus::SettingsRefused);
    ModuleModel model;
    converse(model, bt1058_test::kManySteps);
    EXPECT_EQ(status(), BtStatus::SettingsRefused);
    EXPECT_EQ(count(kModeGet), 1);
}

// uses-cert: stamp GOLD 5C06-3F34-065C-CA8F
TEST_F(SessionFixture, NoAnswerIsRetriedAfterThePause)
{
    tickAt(kStartMs);
    identify();
    write();
    const std::uint32_t lost = kStartMs + bt1058::kBtCommandTimeoutMs;
    tickAt(lost);
    EXPECT_EQ(status(), BtStatus::NoAnswer);
    tickAt(lost + bt1058::kBtRetryPauseMs - 1);
    EXPECT_EQ(status(), BtStatus::NoAnswer);
    tickAt(lost + bt1058::kBtRetryPauseMs);
    EXPECT_EQ(status(), BtStatus::Configuring);
    EXPECT_EQ(write(), kVersionGet);
}

// uses-cert: stamp GOLD 0396-E9F9-E29F-4955
TEST_F(SessionFixture, AQueryAnsweredWithoutItsValueIsNoAnswer)
{
    tickAt(kStartMs);
    identify();
    write();
    say("OK");
    EXPECT_EQ(status(), BtStatus::NoAnswer);
}

// uses-cert: stamp GOLD 7944-BBAC-397F-8B6E
TEST_F(SessionFixture, OnlyOneCommandIsInFlight)
{
    tickAt(kStartMs);
    identify();
    write();
    session_.openPairing(at(kStartMs));
    EXPECT_FALSE(session_.nextLine(at(kStartMs)).has_value());
    ModuleModel model;
    answer(model, kModeGet);
    EXPECT_EQ(write(), "AT+AUXCFG\r\n");
}

// uses-cert: stamp GOLD 9C12-3543-B6A2-2B8A
TEST_F(SessionFixture, PairingFollowsTheSettingsAndRefusalsAreCounted)
{
    ModuleModel model;
    converse(model, bt1058_test::kSettleSteps);
    session_.openPairing(at(nowMs_));
    EXPECT_EQ(write(), "AT+PAIR=1\r\n");
    say("ERROR");
    EXPECT_EQ(session_.features().pairingRefusals(), 1);
    session_.openPairing(at(nowMs_));
    EXPECT_EQ(write(), "AT+PAIR=1\r\n");
    say("OK");
    tickAt(nowMs_ + bt1058::kBtPairWindowMs);
    EXPECT_EQ(write(), "AT+PAIR=0\r\n");
    say("OK");
    EXPECT_EQ(session_.features().pairingRefusals(), 1);
}

// uses-cert: stamp GOLD FB4A-0551-101D-CC3E
TEST_F(SessionFixture, ThePairingWindowClosesByItself)
{
    ModuleModel model;
    converse(model, bt1058_test::kSettleSteps);
    session_.openPairing(at(nowMs_));
    converse(model, bt1058_test::kManySteps);
    EXPECT_EQ(count("AT+PAIR=1\r\n"), 1);
    EXPECT_EQ(count("AT+PAIR=0\r\n"), 2);
}

// uses-cert: stamp GOLD 0F91-03EA-AAB7-E10C
TEST_F(SessionFixture, ThreeUnansweredQueriesLoseTheModule)
{
    ModuleModel model;
    converse(model, bt1058_test::kSettleSteps);
    session_.consumeSignal();
    for (std::uint32_t miss = 0; miss < bt1058::kBtPingMissesForLost;
         ++miss) {
        tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs);
        EXPECT_EQ(session_.moduleSignal(), ModuleSignal::Silent);
        EXPECT_EQ(write(), kPoll);
    }
    tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs);
    EXPECT_EQ(session_.moduleSignal(), ModuleSignal::Lost);
    tickAt(nowMs_, BtPhase::NoAnswer);
    EXPECT_EQ(session_.moduleSignal(), ModuleSignal::Silent);
}

// uses-cert: stamp GOLD 6C24-CDC1-CA00-C042
TEST_F(SessionFixture, AnAnsweredPingForgetsTheMissedOnes)
{
    ModuleModel model;
    converse(model, bt1058_test::kSettleSteps);
    for (std::uint32_t miss = 1; miss < bt1058::kBtPingMissesForLost;
         ++miss) {
        tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs);
        write();
    }
    say("OK");
    session_.consumeSignal();
    tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs);
    write();
    tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs);
    EXPECT_EQ(session_.moduleSignal(), ModuleSignal::Silent);
}

// uses-cert: stamp GOLD 97B2-8C63-E8F9-5836
TEST_F(SessionFixture, ARestartIsAskedAfterItsSettleTime)
{
    ModuleModel model(bt1058_test::wrongSettings());
    reachRestart(model);
    session_.openPairing(at(nowMs_));
    tickAt(kStartMs + bt1058::kBtRestartSettleMs - 1);
    EXPECT_EQ(write(), "");
    tickAt(kStartMs + bt1058::kBtRestartSettleMs);
    EXPECT_EQ(write(), kPing);
    say("OK");
    EXPECT_EQ(write(), kVersionGet);
}

// uses-cert: stamp GOLD 783E-2865-3022-5D21
TEST_F(SessionFixture, PingsMissedDuringARestartLoseNothing)
{
    ModuleModel model(bt1058_test::wrongSettings());
    reachRestart(model);
    session_.consumeSignal();
    while (nowMs_ < kStartMs + bt1058::kBtBannerTimeoutMs - kStepMs) {
        tickAt(nowMs_ + kStepMs);
        write();
        ASSERT_EQ(session_.moduleSignal(), ModuleSignal::Silent);
    }
    EXPECT_EQ(status(), BtStatus::Configuring);
    tickAt(kStartMs + bt1058::kBtBannerTimeoutMs);
    EXPECT_EQ(status(), BtStatus::NoAnswer);
}

// uses-cert: stamp GOLD D8BD-60F6-FD2B-9A3E
TEST_F(SessionFixture, OnlyACutSupplyAllowsAnotherReboot)
{
    ModuleModel model(bt1058_test::wrongSettings(), Memory::Forgets);
    converse(model, bt1058_test::kSettleSteps);
    tickAt(nowMs_, BtPhase::ResetLow);
    converse(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(count(kReboot), 1);
    tickAt(nowMs_, BtPhase::Off);
    converse(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(count(kReboot), 2);
}

// uses-cert: stamp GOLD 0CC4-5380-43BB-9655
TEST_F(SessionFixture, WaitingForTheModuleAsksOnlyThePing)
{
    tickAt(kStartMs, BtPhase::WaitingModule);
    session_.openPairing(at(nowMs_));
    tickAt(kStartMs + bt1058::kBtFirstPingMs - 1, BtPhase::WaitingModule);
    EXPECT_EQ(write(), "");
    tickAt(kStartMs + bt1058::kBtFirstPingMs, BtPhase::WaitingModule);
    EXPECT_EQ(write(), kPing);
    tickAt(nowMs_ + bt1058::kBtPingPeriodMs, BtPhase::WaitingModule);
    EXPECT_EQ(write(), "");
    tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs, BtPhase::WaitingModule);
    EXPECT_EQ(write(), kPing);
    say("OK");
    EXPECT_EQ(session_.moduleSignal(), ModuleSignal::Heard);
    tickAt(nowMs_ + bt1058::kBtPingPeriodMs, BtPhase::WaitingModule);
    EXPECT_EQ(write(), kPing);
}

// uses-cert: stamp GOLD 44BD-094A-BEA9-621B
TEST_F(SessionFixture, PingsMissedWhileWaitingNeverLoseTheModule)
{
    tickAt(kStartMs, BtPhase::WaitingModule);
    tickAt(kStartMs + bt1058::kBtFirstPingMs, BtPhase::WaitingModule);
    for (std::uint32_t miss = 0; miss <= bt1058::kBtPingMissesForLost;
         ++miss) {
        EXPECT_EQ(write(), kPing);
        tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs, BtPhase::WaitingModule);
        EXPECT_EQ(session_.moduleSignal(), ModuleSignal::Silent);
    }
}

// uses-cert: stamp GOLD 9BFD-2B2B-D8F3-2E93
TEST_F(SessionFixture, APingOfTheWaitThatTimesOutInReadyIsNotAMiss)
{
    tickAt(kStartMs, BtPhase::WaitingModule);
    tickAt(kStartMs + bt1058::kBtFirstPingMs, BtPhase::WaitingModule);
    ASSERT_EQ(write(), kPing);
    const std::uint32_t readyMs = nowMs_;
    tickAt(readyMs);
    tickAt(readyMs + bt1058::kBtCommandTimeoutMs);
    EXPECT_EQ(write(), kVersionGet);
    tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs);
    EXPECT_EQ(write(), kModeGet);
    tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs);
    tickAt(readyMs + bt1058::kBtFirstPingMs);
    for (std::uint32_t miss = 1; miss < bt1058::kBtPingMissesForLost;
         ++miss) {
        ASSERT_EQ(write(), kPing);
        tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs);
    }
    EXPECT_EQ(session_.moduleSignal(), ModuleSignal::Silent);
}

// uses-cert: stamp GOLD 69C7-13A3-B2E6-67B1
TEST_F(SessionFixture, ALostSupplyOrAResetForgetsThePairing)
{
    ModuleModel model;
    converse(model, bt1058_test::kSettleSteps);
    for (const BtPhase phase :
         {BtPhase::Off, BtPhase::ResetLow, BtPhase::NoAnswer}) {
        session_.openPairing(at(nowMs_));
        tickAt(nowMs_, phase);
        converse(model, bt1058_test::kSettleSteps);
        EXPECT_EQ(count("AT+PAIR=1\r\n"), 0);
    }
}

// uses-cert: stamp GOLD F500-3CB8-7FEB-B304
TEST_F(SessionFixture, AWrittenPairOnIsNotFollowedByPairOffAfterAPowerCut)
{
    ModuleModel model;
    converse(model, bt1058_test::kSettleSteps);
    session_.openPairing(at(nowMs_));
    ASSERT_EQ(write(), "AT+PAIR=1\r\n");
    say("OK");
    tickAt(nowMs_, BtPhase::Off);
    converse(model, bt1058_test::kManySteps);
    EXPECT_EQ(count("AT+PAIR=1\r\n"), 1);
    EXPECT_EQ(count("AT+PAIR=0\r\n"), 2);
}

// uses-cert: stamp GOLD 0263-2E59-022A-18C1
TEST_F(SessionFixture, APairingAskedWhileUnpoweredIsDropped)
{
    tickAt(kStartMs, BtPhase::Off);
    session_.openPairing(at(nowMs_));
    tickAt(nowMs_ + kStepMs, BtPhase::Off);
    ModuleModel model;
    converse(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(count("AT+PAIR=1\r\n"), 0);
}

/// Settings queries left without answer are tried again after growing
/// pauses.
// uses-cert: stamp GOLD 260B-6572-4766-3BE4
TEST_F(SessionFixture, SilentSettingsAreRetriedLessAndLessOften)
{
    tickAt(kStartMs);
    identify();
    write();
    tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs);
    tickAt(nowMs_ + bt1058::kBtRetryPauseMs);
    ASSERT_EQ(status(), BtStatus::Configuring);
    identify();
    write();
    tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs);
    tickAt(nowMs_ + bt1058::kBtRetryPauseMs);
    EXPECT_EQ(status(), BtStatus::NoAnswer);
    tickAt(nowMs_ + bt1058::kBtRetryPauseMs);
    EXPECT_EQ(status(), BtStatus::Configuring);
}

}  // namespace
