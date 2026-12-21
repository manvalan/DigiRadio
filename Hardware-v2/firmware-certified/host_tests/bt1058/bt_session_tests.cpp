// uses-cert: stamp-file GOLD C34B-1F9F-AF2E-4742
/// @file
/// Tests of the conversation with a powered BT1058.
#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "bt1058/bt_channel_constants.hpp"
#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_module_session.hpp"
#include "bt1058/bt_session_constants.hpp"
#include "bt_module_model.hpp"
#include "bt_test_constants.hpp"

namespace {

using boot::BtStatus;
using bt1058::BtPhase;
using bt1058::ModuleSignal;
using bt1058_test::kStartMs;
using bt1058_test::kStepMs;
using bt1058_test::Memory;
using bt1058_test::ModuleModel;

constexpr std::string_view kModeGet = "AT+MODCFG\r\n";
constexpr std::string_view kPing = "AT\r\n";
constexpr std::string_view kReboot = "AT+REBOOT\r\n";

/// Fixture: a session ticked by hand, and every line it wrote.
// uses-cert: stamp GOLD CD39-C52F-DFDB-5DE6
class SessionFixture : public ::testing::Test {
protected:
    bt1058::BtModuleSession session_;
    std::vector<std::string> written_;
    std::uint32_t nowMs_ = kStartMs;

    // uses-cert: stamp GOLD 3A40-CE2C-8CEB-7639
    void say(std::string_view line)
    {
        session_.onEvent(bt1058::parseBtLine(line), nowMs_);
    }

    // uses-cert: stamp GOLD B35D-16E7-E614-E117
    void tickAt(std::uint32_t nowMs, BtPhase phase = BtPhase::Ready)
    {
        nowMs_ = nowMs;
        session_.tick(nowMs_, phase);
    }

    /// Writes the pending line, if any, and returns it.
    // uses-cert: stamp GOLD 0E77-FEDA-6BC0-CC64
    std::string write()
    {
        const auto out = session_.nextLine(nowMs_);
        if (!out) {
            return {};
        }
        session_.markWritten(out->owner, nowMs_);
        written_.emplace_back(out->line);
        return written_.back();
    }

    /// Runs the given ticks with a module that answers at once.
    // uses-cert: stamp GOLD 82FC-B1B1-D5D4-55D1
    void converse(ModuleModel& model, std::uint32_t steps)
    {
        for (std::uint32_t step = 0; step < steps; ++step) {
            tickAt(nowMs_ + kStepMs);
            const std::string line = write();
            if (!line.empty()) {
                answer(model, line);
            }
        }
    }

    // uses-cert: stamp GOLD A8EB-815D-1188-ACE9
    void answer(ModuleModel& model, std::string_view line)
    {
        bt1058_test::Replies replies;
        model.take(line, replies);
        for (const std::string& reply : replies) {
            say(reply);
        }
    }

    // uses-cert: stamp GOLD 18C4-31C8-DD7E-284E
    auto count(std::string_view line) const
    {
        return std::ranges::count(written_, line);
    }

    // uses-cert: stamp GOLD 37FC-3D0D-D59D-E8A5
    BtStatus status() const { return session_.status(BtPhase::Ready); }

    /// Writes the lines of a model with wrong settings up to the reboot.
    // uses-cert: stamp GOLD D684-280C-8D0A-CC60
    void reachRestart(ModuleModel& model)
    {
        tickAt(kStartMs);
        for (std::string line = write(); line != kReboot; line = write()) {
            ASSERT_FALSE(line.empty());
            answer(model, line);
        }
    }
};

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

// uses-cert: stamp GOLD 9E56-A250-0948-BE5D
TEST_F(SessionFixture, NothingIsWrittenBeforeTheFirstPingTime)
{
    session_.openPairing(kStartMs);
    for (const BtPhase phase : {BtPhase::Off, BtPhase::ResetLow,
                                BtPhase::WaitingModule, BtPhase::NoAnswer}) {
        tickAt(kStartMs, phase);
        EXPECT_FALSE(session_.nextLine(nowMs_).has_value());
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

// uses-cert: stamp GOLD 0BC9-3C32-396A-8E2F
TEST_F(SessionFixture, ReadyStartsWithTheModeQuery)
{
    tickAt(kStartMs);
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

// uses-cert: stamp GOLD 711B-B298-988E-4F47
TEST_F(SessionFixture, ARefusalStaysAndIsNotRetried)
{
    tickAt(kStartMs);
    write();
    say("ERROR");
    EXPECT_EQ(status(), BtStatus::SettingsRefused);
    ModuleModel model;
    converse(model, bt1058_test::kManySteps);
    EXPECT_EQ(status(), BtStatus::SettingsRefused);
    EXPECT_EQ(count(kModeGet), 1);
}

// uses-cert: stamp GOLD FC5A-B534-9342-FC33
TEST_F(SessionFixture, NoAnswerIsRetriedAfterThePause)
{
    tickAt(kStartMs);
    write();
    const std::uint32_t lost = kStartMs + bt1058::kBtCommandTimeoutMs;
    tickAt(lost);
    EXPECT_EQ(status(), BtStatus::NoAnswer);
    tickAt(lost + bt1058::kBtRetryPauseMs - 1);
    EXPECT_EQ(status(), BtStatus::NoAnswer);
    tickAt(lost + bt1058::kBtRetryPauseMs);
    EXPECT_EQ(status(), BtStatus::Configuring);
    EXPECT_EQ(write(), kModeGet);
}

// uses-cert: stamp GOLD 9046-E84F-A3BD-B77F
TEST_F(SessionFixture, AQueryAnsweredWithoutItsValueIsNoAnswer)
{
    tickAt(kStartMs);
    write();
    say("OK");
    EXPECT_EQ(status(), BtStatus::NoAnswer);
}

// uses-cert: stamp GOLD EE8C-89D6-69BF-3705
TEST_F(SessionFixture, OnlyOneCommandIsInFlight)
{
    tickAt(kStartMs);
    write();
    session_.openPairing(kStartMs);
    EXPECT_FALSE(session_.nextLine(kStartMs).has_value());
    ModuleModel model;
    answer(model, kModeGet);
    EXPECT_EQ(write(), "AT+AUXCFG\r\n");
}

// uses-cert: stamp GOLD 457A-8EF4-B172-4CB2
TEST_F(SessionFixture, PairingFollowsTheSettingsAndRefusalsAreCounted)
{
    ModuleModel model;
    converse(model, bt1058_test::kSettleSteps);
    session_.openPairing(nowMs_);
    EXPECT_EQ(write(), "AT+PAIR=1\r\n");
    say("ERROR");
    EXPECT_EQ(session_.features().pairingRefusals(), 1);
    session_.closePairing();
    EXPECT_EQ(write(), "AT+PAIR=0\r\n");
    say("OK");
    EXPECT_EQ(session_.features().pairingRefusals(), 1);
}

// uses-cert: stamp GOLD 45B0-B999-E4A3-96C8
TEST_F(SessionFixture, ThePairingWindowClosesByItself)
{
    ModuleModel model;
    converse(model, bt1058_test::kSettleSteps);
    session_.openPairing(nowMs_);
    converse(model, bt1058_test::kManySteps);
    EXPECT_EQ(count("AT+PAIR=1\r\n"), 1);
    EXPECT_EQ(count("AT+PAIR=0\r\n"), 1);
}

// uses-cert: stamp GOLD DF32-8FE0-070A-E9A9
TEST_F(SessionFixture, PingsStartLaterAndThenRepeat)
{
    ModuleModel model;
    tickAt(kStartMs);
    for (std::string line = write(); !line.empty(); line = write()) {
        answer(model, line);
    }
    tickAt(kStartMs + bt1058::kBtFirstPingMs - 1);
    EXPECT_EQ(write(), "");
    tickAt(kStartMs + bt1058::kBtFirstPingMs);
    EXPECT_EQ(write(), kPing);
    say("OK");
    tickAt(nowMs_ + bt1058::kBtPingPeriodMs - 1);
    EXPECT_EQ(write(), "");
    tickAt(nowMs_ + 1);
    EXPECT_EQ(write(), kPing);
}

// uses-cert: stamp GOLD E1A6-89CD-A369-42A0
TEST_F(SessionFixture, ThreeMissedPingsLoseTheModule)
{
    ModuleModel model;
    converse(model, bt1058_test::kSettleSteps);
    session_.consumeSignal();
    for (std::uint32_t miss = 0; miss < bt1058::kBtPingMissesForLost;
         ++miss) {
        tickAt(nowMs_ + bt1058::kBtCommandTimeoutMs);
        EXPECT_EQ(session_.moduleSignal(), ModuleSignal::Silent);
        EXPECT_EQ(write(), kPing);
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

// uses-cert: stamp GOLD 370C-0911-6F62-090D
TEST_F(SessionFixture, ARestartIsAskedAfterItsSettleTime)
{
    ModuleModel model(bt1058_test::wrongSettings());
    reachRestart(model);
    session_.openPairing(nowMs_);
    tickAt(kStartMs + bt1058::kBtRestartSettleMs - 1);
    EXPECT_EQ(write(), "");
    tickAt(kStartMs + bt1058::kBtRestartSettleMs);
    EXPECT_EQ(write(), kPing);
    say("OK");
    EXPECT_EQ(write(), kModeGet);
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

// uses-cert: stamp GOLD F1D7-497B-24D9-29C0
TEST_F(SessionFixture, WaitingForTheModuleAsksOnlyThePing)
{
    tickAt(kStartMs, BtPhase::WaitingModule);
    session_.openPairing(nowMs_);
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

// uses-cert: stamp GOLD 720B-3950-213E-8E38
TEST_F(SessionFixture, APingOfTheWaitThatTimesOutInReadyIsNotAMiss)
{
    tickAt(kStartMs, BtPhase::WaitingModule);
    tickAt(kStartMs + bt1058::kBtFirstPingMs, BtPhase::WaitingModule);
    ASSERT_EQ(write(), kPing);
    const std::uint32_t readyMs = nowMs_;
    tickAt(readyMs);
    tickAt(readyMs + bt1058::kBtCommandTimeoutMs);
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

// uses-cert: stamp GOLD 33EE-71F1-9FED-83D3
TEST_F(SessionFixture, ALostSupplyOrAResetForgetsThePairing)
{
    ModuleModel model;
    converse(model, bt1058_test::kSettleSteps);
    for (const BtPhase phase :
         {BtPhase::Off, BtPhase::ResetLow, BtPhase::NoAnswer}) {
        session_.openPairing(nowMs_);
        tickAt(nowMs_, phase);
        converse(model, bt1058_test::kSettleSteps);
        EXPECT_EQ(count("AT+PAIR=1\r\n"), 0);
    }
}

// uses-cert: stamp GOLD A77D-5E5D-8D73-5E84
TEST_F(SessionFixture, AWrittenPairOnIsNotFollowedByPairOffAfterAPowerCut)
{
    ModuleModel model;
    converse(model, bt1058_test::kSettleSteps);
    session_.openPairing(nowMs_);
    ASSERT_EQ(write(), "AT+PAIR=1\r\n");
    say("OK");
    tickAt(nowMs_, BtPhase::Off);
    converse(model, bt1058_test::kManySteps);
    EXPECT_EQ(count("AT+PAIR=1\r\n"), 1);
    EXPECT_EQ(count("AT+PAIR=0\r\n"), 0);
}

// uses-cert: stamp GOLD D94E-46D5-110A-C953
TEST_F(SessionFixture, APairingAskedWhileUnpoweredIsDropped)
{
    tickAt(kStartMs, BtPhase::Off);
    session_.openPairing(nowMs_);
    tickAt(nowMs_ + kStepMs, BtPhase::Off);
    ModuleModel model;
    converse(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(count("AT+PAIR=1\r\n"), 0);
}

}  // namespace
