// uses-cert: stamp-file GOLD 3D0F-E7D0-9EF5-5870
/// @file
/// Tests of the periodic service of the BT1058 on fake UART, pins and supply.
#include <gtest/gtest.h>

#include <string>

#include "bt1058/bt_constants.hpp"
#include "bt1058/bt_session_constants.hpp"
#include "bt_service_rig.hpp"
#include "composition/bt_check.hpp"

namespace {

using boot::BtStatus;
using bt1058::A2dpState;
using bt1058::AnalogState;
using bt1058::BtPairingState;
using bt1058::BtPinMode;
using bt1058_test::kStepMs;
using bt1058_test::LineCalls;
using bt1058_test::Lines;
using bt1058_test::Memory;
using bt1058_test::ModuleModel;
using bt1058_test::ServiceFixture;
using bt1058_test::Writes;

constexpr char kVersionGet[] = "AT+VER\r\n";
constexpr char kModeGet[] = "AT+MODCFG\r\n";
constexpr char kPing[] = "AT\r\n";
constexpr char kReboot[] = "AT+REBOOT\r\n";
constexpr char kPoll[] = "AT+A2DPSTAT\r\n";

/// A clock that stands still.
// uses-cert: stamp GOLD D386-EDA7-7E30-AF5C
class StoppedClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD 0A02-C040-6192-8554
    core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{1}};
    }
};

// uses-cert: stamp GOLD 522C-58EC-42D5-D1DA
TEST_F(ServiceFixture, AnalogOffMovesNoByteAndDrivesNoPin)
{
    board_.analog.state = AnalogState::Off;
    board_.log.incoming = "OK\r\n";
    for (std::uint32_t done = 0; done < bt1058_test::kManySteps; ++done) {
        step();
    }
    EXPECT_EQ(board_.log.reads, 0);
    EXPECT_TRUE(board_.log.written.empty());
    EXPECT_EQ(board_.pins.reset, BtPinMode::Float);
    EXPECT_EQ(board_.pins.sysCtrl, BtPinMode::Float);
    EXPECT_EQ(status(), BtStatus::AnalogOff);
}

// uses-cert: stamp GOLD 1553-7ECA-E889-D4D8
TEST_F(ServiceFixture, ResetsWaitsThenAsksTheModeOnTheBanner)
{
    step();
    EXPECT_EQ(status(), BtStatus::Resetting);
    EXPECT_EQ(board_.pins.reset, BtPinMode::Low);
    step();
    EXPECT_EQ(status(), BtStatus::WaitingModule);
    EXPECT_EQ(board_.pins.sysCtrl, BtPinMode::High);
    EXPECT_TRUE(board_.log.written.empty());
    board_.log.incoming = "+VER=1\r\n";
    step();
    EXPECT_EQ(status(), BtStatus::Configuring);
    ASSERT_EQ(board_.log.written.size(), 1);
    EXPECT_EQ(board_.log.written.front(), kVersionGet);
}

// uses-cert: stamp GOLD 960E-7E47-1C1D-8CDD
TEST_F(ServiceFixture, RightSettingsMakeItReady)
{
    ModuleModel model;
    startWith(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(status(), BtStatus::Ready);
    EXPECT_EQ(count(kReboot), 0);
}

// uses-cert: stamp GOLD 68D9-44D3-D886-337C
TEST_F(ServiceFixture, WrongSettingsTakeOneReboot)
{
    ModuleModel model(bt1058_test::wrongSettings());
    startWith(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(status(), BtStatus::Ready);
    EXPECT_EQ(count(kReboot), 1);
}

// uses-cert: stamp GOLD 309A-C521-C300-5B8F
TEST_F(ServiceFixture, SettingsThatDoNotPersistAreReported)
{
    ModuleModel model(bt1058_test::wrongSettings(), Memory::Forgets);
    startWith(model, bt1058_test::kManySteps);
    EXPECT_EQ(status(), BtStatus::SettingsNotPersisted);
    EXPECT_EQ(count(kReboot), 1);
}

// uses-cert: stamp GOLD 3E73-071F-C651-2E78
TEST_F(ServiceFixture, ARefusalIsReported)
{
    reachWaiting();
    board_.log.incoming = "+VER=1\r\n";
    step();
    board_.log.incoming = "+VER=1\r\nOK\r\n";
    step();
    board_.log.incoming = "+MODCFG=1\r\nOK\r\n";
    step();
    step();
    board_.log.incoming = "ERROR\r\n";
    step();
    EXPECT_EQ(status(), BtStatus::SettingsRefused);
}

// uses-cert: stamp GOLD 93F5-A1F2-2D7E-65A0
TEST_F(ServiceFixture, ASilentModuleIsNoAnswer)
{
    reachWaiting();
    nowMs_ += bt1058::kBtBannerTimeoutMs;
    step();
    EXPECT_EQ(status(), BtStatus::NoAnswer);
    EXPECT_TRUE(board_.log.written.empty());
}

// uses-cert: stamp GOLD 16B2-2BE0-B264-F7AF
TEST_F(ServiceFixture, WithoutABannerAnOkToThePingMakesItReady)
{
    reachWaiting();
    const std::uint32_t highMs = nowMs_;
    while (nowMs_ < highMs + bt1058::kBtFirstPingMs - kStepMs) {
        step();
    }
    EXPECT_TRUE(board_.log.written.empty());
    step();
    ASSERT_EQ(board_.log.written.size(), 1);
    EXPECT_EQ(board_.log.written.front(), kPing);
    board_.log.incoming = "OK\r\n";
    step();
    EXPECT_EQ(status(), BtStatus::Configuring);
    EXPECT_EQ(board_.log.written.back(), kVersionGet);
    ModuleModel model;
    answer(model, kVersionGet);
    converse(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(status(), BtStatus::Ready);
}

// uses-cert: stamp GOLD FD5F-8002-1FDC-6DE7
TEST_F(ServiceFixture, AModuleThatIgnoresThePingsIsNoAnswerOnTime)
{
    reachWaiting();
    const std::uint32_t highMs = nowMs_;
    while (nowMs_ < highMs + bt1058::kBtBannerTimeoutMs) {
        step();
        ASSERT_EQ(status(), BtStatus::WaitingModule);
    }
    step();
    EXPECT_EQ(status(), BtStatus::NoAnswer);
    EXPECT_FALSE(board_.log.written.empty());
    EXPECT_EQ(count(kPing), board_.log.written.size());
}

// uses-cert: stamp GOLD BA59-8E9F-18DD-1A0F
TEST_F(ServiceFixture, LostPingsResetTheModuleAgain)
{
    ModuleModel model;
    startWith(model, bt1058_test::kSettleSteps);
    for (std::uint32_t done = 0;
         done < bt1058_test::kManySteps && status() == BtStatus::Ready;
         ++done) {
        step();
    }
    EXPECT_EQ(status(), BtStatus::NoAnswer);
    nowMs_ += bt1058::kBtRetryPauseMs;
    step();
    EXPECT_EQ(status(), BtStatus::Resetting);
    EXPECT_EQ(board_.pins.reset, BtPinMode::Low);
}

// uses-cert: stamp GOLD 2A28-C478-D9C5-1472
TEST_F(ServiceFixture, AFailedWriteIsRepeatedAtTheNextTick)
{
    reachWaiting();
    board_.log.writes = Writes::Fail;
    board_.log.incoming = "+VER=1\r\n";
    step();
    EXPECT_TRUE(board_.log.written.empty());
    board_.log.writes = Writes::Succeed;
    step();
    ASSERT_EQ(board_.log.written.size(), 1);
    EXPECT_EQ(board_.log.written.front(), kVersionGet);
}

// uses-cert: stamp GOLD F9F3-43D8-F3B0-BDFA
TEST_F(ServiceFixture, CuttingTheSupplyDropsTheHalfLineAndThePins)
{
    reachWaiting();
    board_.log.incoming = "+VE";
    step();
    board_.analog.state = AnalogState::Off;
    step();
    EXPECT_EQ(board_.pins.reset, BtPinMode::Float);
    EXPECT_EQ(status(), BtStatus::AnalogOff);
    board_.analog.state = AnalogState::On;
    reachWaiting();
    board_.log.incoming = "R=1\r\n";
    step();
    EXPECT_EQ(status(), BtStatus::WaitingModule);
}

// uses-cert: stamp GOLD FE8E-C540-F923-1743
TEST_F(ServiceFixture, OneTickReadsABoundedNumberOfBlocks)
{
    board_.log.incoming = std::string(bt1058_test::kFloodBytes, 'x');
    step();
    EXPECT_EQ(board_.log.reads, bt1058::kBtReadChunksPerTick);
    EXPECT_EQ(board_.log.incoming.size(),
              bt1058_test::kFloodBytes -
                  bt1058::kBtReadChunksPerTick * bt1058::kBtReadChunkBytes);
}

// uses-cert: stamp GOLD 8C1D-2220-F90C-7093
TEST_F(ServiceFixture, ShutDownReleasesThePinsAndStopsForGood)
{
    reachWaiting();
    service_.shutDown();
    EXPECT_EQ(board_.pins.reset, BtPinMode::Float);
    EXPECT_EQ(board_.pins.sysCtrl, BtPinMode::Float);
    EXPECT_EQ(status(), BtStatus::Stopped);
    const std::size_t reads = board_.log.reads;
    board_.log.incoming = "+VER=1\r\n";
    step();
    EXPECT_EQ(board_.log.reads, reads);
    EXPECT_TRUE(board_.log.written.empty());
    EXPECT_EQ(board_.pins.reset, BtPinMode::Float);
    EXPECT_EQ(status(), BtStatus::Stopped);
}

// uses-cert: stamp GOLD 22A9-1400-1E4E-DE93
TEST_F(ServiceFixture, NeverConnectsWithTheSupplyOffFromTheStart)
{
    board_.analog.state = AnalogState::Off;
    for (std::uint32_t done = 0; done < bt1058_test::kManySteps; ++done) {
        step();
    }
    EXPECT_EQ(board_.log.lines.connects, 0);
    EXPECT_EQ(board_.log.lines.releases, 0);
}

// uses-cert: stamp GOLD 8DA5-6B35-7E99-9EF7
TEST_F(ServiceFixture, ConnectsOnceBeforeTheFirstByte)
{
    ModuleModel model;
    startWith(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(board_.log.lines.connects, 1);
    EXPECT_EQ(board_.log.lines.strayUses, 0);
    EXPECT_EQ(status(), BtStatus::Ready);
}

// uses-cert: stamp GOLD 661F-6AF7-9A67-FCC9
TEST_F(ServiceFixture, ReleasesTheLinesOnceWhenTheSupplyGoesOff)
{
    reachWaiting();
    board_.analog.state = AnalogState::Off;
    const std::size_t reads = board_.log.reads;
    step();
    step();
    EXPECT_EQ(board_.log.lines.releases, 1);
    EXPECT_EQ(board_.log.lines.state, Lines::Released);
    EXPECT_EQ(board_.log.reads, reads);
}

// uses-cert: stamp GOLD 29E8-B909-1E21-AB27
TEST_F(ServiceFixture, ConnectsAgainWhenTheSupplyReturns)
{
    ModuleModel model;
    startWith(model, bt1058_test::kSettleSteps);
    board_.analog.state = AnalogState::Off;
    step();
    board_.analog.state = AnalogState::On;
    startWith(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(board_.log.lines.connects, 2);
    EXPECT_EQ(board_.log.lines.releases, 1);
    EXPECT_EQ(board_.log.lines.strayUses, 0);
    EXPECT_EQ(status(), BtStatus::Ready);
}

// uses-cert: stamp GOLD 6EE5-6E9F-4A2E-D9ED
TEST_F(ServiceFixture, AFailedConnectionMovesNoByteAndIsRepeated)
{
    board_.log.lines.calls = LineCalls::Fail;
    board_.log.incoming = "+VER=1\r\n";
    reachWaiting();
    EXPECT_EQ(board_.log.reads, 0);
    EXPECT_TRUE(board_.log.written.empty());
    EXPECT_EQ(board_.log.lines.connects, 2);
    EXPECT_EQ(service_.lineFailures(), 2);
    board_.log.lines.calls = LineCalls::Succeed;
    step();
    EXPECT_EQ(board_.log.lines.state, Lines::Connected);
    EXPECT_EQ(status(), BtStatus::Configuring);
}

// uses-cert: stamp GOLD FC69-ABBB-27B5-CED8
TEST_F(ServiceFixture, LinesThatNeverConnectEndInNoAnswerWithoutAByte)
{
    board_.log.lines.calls = LineCalls::Fail;
    reachWaiting();
    nowMs_ += bt1058::kBtBannerTimeoutMs;
    step();
    EXPECT_EQ(status(), BtStatus::NoAnswer);
    EXPECT_TRUE(board_.log.written.empty());
    EXPECT_EQ(board_.log.lines.strayUses, 0);
}

// uses-cert: stamp GOLD 14BC-8D27-B304-216C
TEST_F(ServiceFixture, AFailedReleaseIsCountedAndRepeated)
{
    reachWaiting();
    board_.log.lines.calls = LineCalls::Fail;
    board_.analog.state = AnalogState::Off;
    const std::size_t reads = board_.log.reads;
    step();
    EXPECT_EQ(service_.lineFailures(), 1);
    EXPECT_EQ(board_.log.reads, reads);
    board_.log.lines.calls = LineCalls::Succeed;
    step();
    step();
    EXPECT_EQ(board_.log.lines.releases, 2);
    EXPECT_EQ(board_.log.lines.state, Lines::Released);
}

// uses-cert: stamp GOLD 6BDB-CB9D-F9E1-2D04
TEST_F(ServiceFixture, ShutDownReleasesTheLines)
{
    reachWaiting();
    service_.shutDown();
    EXPECT_EQ(board_.log.lines.releases, 1);
    EXPECT_EQ(board_.log.lines.state, Lines::Released);
}

// uses-cert: stamp GOLD 99F2-8B6B-695D-8738
TEST_F(ServiceFixture, TheQueriesStopWithTheSupply)
{
    ModuleModel model;
    startWith(model, bt1058_test::kSettleSteps);
    EXPECT_GT(count(kPoll), 1);
    board_.analog.state = AnalogState::Off;
    const std::size_t written = board_.log.written.size();
    for (std::uint32_t done = 0; done < bt1058_test::kManySteps; ++done) {
        step();
    }
    EXPECT_EQ(board_.log.written.size(), written);
}

// uses-cert: stamp GOLD 1221-AE25-E5C0-26BC
TEST_F(ServiceFixture, AMissedPowerCycleRedoesTheLinesAndTheReset)
{
    ModuleModel model;
    startWith(model, bt1058_test::kSettleSteps);
    board_.analog.epoch = board_.analog.epoch.next();
    step();
    EXPECT_EQ(board_.log.lines.releases, 1);
    EXPECT_EQ(board_.log.lines.connects, 2);
    EXPECT_EQ(board_.log.lines.state, Lines::Connected);
    EXPECT_EQ(board_.pins.reset, BtPinMode::Low);
    EXPECT_EQ(board_.pins.sysCtrl, BtPinMode::Low);
    EXPECT_EQ(status(), BtStatus::Resetting);
    EXPECT_EQ(board_.link.a2dp(), A2dpState::Unknown);
    step();
    EXPECT_EQ(status(), BtStatus::WaitingModule);
    EXPECT_EQ(board_.log.lines.connects, 2);
}

// uses-cert: stamp GOLD EC99-E0B3-977F-7356
TEST_F(ServiceFixture, AfterAMissedCycleTheSessionStartsOver)
{
    ModuleModel model;
    startWith(model, bt1058_test::kSettleSteps);
    board_.pairRequest.requestOpen();
    converse(model, bt1058_test::kSettleSteps);
    ASSERT_EQ(board_.link.pairing(), BtPairingState::Open);
    const auto asked = count(kModeGet);
    board_.analog.epoch = board_.analog.epoch.next();
    step();
    EXPECT_EQ(board_.link.pairing(), BtPairingState::Closed);
    startWith(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(count(kModeGet), asked + 1);
    EXPECT_EQ(status(), BtStatus::Ready);
    EXPECT_EQ(board_.log.lines.strayUses, 0);
}

// uses-cert: stamp GOLD C656-83A6-458A-A702
TEST_F(ServiceFixture, AMissedCycleGivesTheSettingsTheirRebootAgain)
{
    ModuleModel model(bt1058_test::wrongSettings(), Memory::Forgets);
    startWith(model, bt1058_test::kManySteps);
    ASSERT_EQ(status(), BtStatus::SettingsNotPersisted);
    board_.analog.epoch = board_.analog.epoch.next();
    step();
    startWith(model, bt1058_test::kManySteps);
    EXPECT_EQ(count(kReboot), 2);
}

// uses-cert: stamp GOLD 182A-39B7-5B24-46CA
TEST_F(ServiceFixture, AMissedCycleDropsTheHalfLine)
{
    reachWaiting();
    board_.log.incoming = "+VE";
    step();
    board_.analog.epoch = board_.analog.epoch.next();
    reachWaiting();
    board_.log.incoming = "R=1\r\n";
    step();
    EXPECT_EQ(status(), BtStatus::WaitingModule);
}

// uses-cert: stamp GOLD 8F95-DD93-7632-98C6
TEST_F(ServiceFixture, TheSamePowerUpLeavesTheModuleAlone)
{
    board_.analog.epoch = board_.analog.epoch.next();
    ModuleModel model;
    startWith(model, bt1058_test::kSettleSteps);
    converse(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(board_.log.lines.connects, 1);
    EXPECT_EQ(board_.log.lines.releases, 0);
    EXPECT_EQ(board_.pins.reset, BtPinMode::High);
    EXPECT_EQ(status(), BtStatus::Ready);
}

// uses-cert: stamp GOLD 33F3-294F-FF6C-D738
TEST_F(ServiceFixture, ACycleSeenAsOffRestartsOnlyOnce)
{
    ModuleModel model;
    startWith(model, bt1058_test::kSettleSteps);
    board_.analog.state = AnalogState::Off;
    board_.analog.epoch = board_.analog.epoch.next();
    step();
    board_.analog.state = AnalogState::On;
    step();
    EXPECT_EQ(status(), BtStatus::Resetting);
    step();
    EXPECT_EQ(status(), BtStatus::WaitingModule);
    EXPECT_EQ(board_.log.lines.releases, 1);
    EXPECT_EQ(board_.log.lines.connects, 2);
}

}  // namespace

/// The version the module told is published for the health card.
// uses-cert: stamp GOLD 4E2F-C854-9B36-C0B7
TEST_F(ServiceFixture, TheVersionIsPublished)
{
    ModuleModel model(bt1058_test::rightSettings(), Memory::Keeps,
                      bt1058_test::v212());
    startWith(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(board_.cell.firmware(), "FSC-BT1058,V2.1.2,20260923");
}

/// Ten minutes of audio: few queries, no ping, and the diag check of the
/// module never leaves Passed.
// uses-cert: stamp GOLD 5922-B319-A16A-C345
TEST_F(ServiceFixture, TheBtCheckStaysPassedForTenMinutesOfStreaming)
{
    ModuleModel model;
    startWith(model, bt1058_test::kSettleSteps);
    board_.log.incoming = "+A2DPSTAT=4\r\n";
    step();
    const StoppedClock clock;
    const composition::BtCheck check{board_.cell, clock};
    board_.log.written.clear();
    for (std::uint32_t done = 0; done < bt1058_test::kTenMinutesSteps;
         ++done) {
        converse(model, 1);
        ASSERT_EQ(check.read().outcome, diag::Outcome::Passed) << done;
    }
    EXPECT_EQ(count(kPing), 0);
    EXPECT_LE(count(kPoll), bt1058_test::kTenMinutesQueries);
    EXPECT_GE(count(kPoll), bt1058_test::kTenMinutesQueries - 1);
}
