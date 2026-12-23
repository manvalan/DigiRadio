// uses-cert: stamp-file GOLD F5CE-0BFE-544C-3982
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
// uses-cert: stamp GOLD 0BAB-6B60-AA5A-906F
class StoppedClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD 4D9C-AEAA-DC6D-4221
    core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{1}};
    }
};

// uses-cert: stamp GOLD 8B42-42AC-5FFA-93D9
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

// uses-cert: stamp GOLD 06D5-AA4B-10A4-C79B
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

// uses-cert: stamp GOLD 6044-0577-8FAB-D44F
TEST_F(ServiceFixture, RightSettingsMakeItReady)
{
    ModuleModel model;
    startWith(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(status(), BtStatus::Ready);
    EXPECT_EQ(count(kReboot), 0);
}

// uses-cert: stamp GOLD F7F2-33BD-A6B4-B7FB
TEST_F(ServiceFixture, WrongSettingsTakeOneReboot)
{
    ModuleModel model(bt1058_test::wrongSettings());
    startWith(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(status(), BtStatus::Ready);
    EXPECT_EQ(count(kReboot), 1);
}

// uses-cert: stamp GOLD 4D5A-2299-293E-3B99
TEST_F(ServiceFixture, SettingsThatDoNotPersistAreReported)
{
    ModuleModel model(bt1058_test::wrongSettings(), Memory::Forgets);
    startWith(model, bt1058_test::kManySteps);
    EXPECT_EQ(status(), BtStatus::SettingsNotPersisted);
    EXPECT_EQ(count(kReboot), 1);
}

// uses-cert: stamp GOLD 2386-C328-7D48-8668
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

// uses-cert: stamp GOLD D651-764A-694C-B162
TEST_F(ServiceFixture, ASilentModuleIsNoAnswer)
{
    reachWaiting();
    nowMs_ += bt1058::kBtBannerTimeoutMs;
    step();
    EXPECT_EQ(status(), BtStatus::NoAnswer);
    EXPECT_TRUE(board_.log.written.empty());
}

// uses-cert: stamp GOLD 1472-4537-9E86-5847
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

// uses-cert: stamp GOLD 061F-BA8A-4D6D-7999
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

// uses-cert: stamp GOLD 9235-8C9B-D7A1-1BB6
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

// uses-cert: stamp GOLD 96B4-F649-CDE0-5F5E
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

// uses-cert: stamp GOLD F564-C3E9-781D-BED2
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

// uses-cert: stamp GOLD 1456-E60F-0EEB-556A
TEST_F(ServiceFixture, OneTickReadsABoundedNumberOfBlocks)
{
    board_.log.incoming = std::string(bt1058_test::kFloodBytes, 'x');
    step();
    EXPECT_EQ(board_.log.reads, bt1058::kBtReadChunksPerTick);
    EXPECT_EQ(board_.log.incoming.size(),
              bt1058_test::kFloodBytes -
                  bt1058::kBtReadChunksPerTick * bt1058::kBtReadChunkBytes);
}

// uses-cert: stamp GOLD 4F1E-FC43-45FC-7041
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

// uses-cert: stamp GOLD 1D65-BB78-724D-23C8
TEST_F(ServiceFixture, NeverConnectsWithTheSupplyOffFromTheStart)
{
    board_.analog.state = AnalogState::Off;
    for (std::uint32_t done = 0; done < bt1058_test::kManySteps; ++done) {
        step();
    }
    EXPECT_EQ(board_.log.lines.connects, 0);
    EXPECT_EQ(board_.log.lines.releases, 0);
}

// uses-cert: stamp GOLD 841D-168F-2E78-E90F
TEST_F(ServiceFixture, ConnectsOnceBeforeTheFirstByte)
{
    ModuleModel model;
    startWith(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(board_.log.lines.connects, 1);
    EXPECT_EQ(board_.log.lines.strayUses, 0);
    EXPECT_EQ(status(), BtStatus::Ready);
}

// uses-cert: stamp GOLD 9605-AE0F-74D8-51E9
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

// uses-cert: stamp GOLD 2212-C1F6-52ED-A823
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

// uses-cert: stamp GOLD DE57-46BE-AAF1-6489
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

// uses-cert: stamp GOLD 5F08-6111-5D65-9F42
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

// uses-cert: stamp GOLD 09E0-8E57-4586-368C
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

// uses-cert: stamp GOLD 1690-FA70-F7A2-2FBD
TEST_F(ServiceFixture, ShutDownReleasesTheLines)
{
    reachWaiting();
    service_.shutDown();
    EXPECT_EQ(board_.log.lines.releases, 1);
    EXPECT_EQ(board_.log.lines.state, Lines::Released);
}

// uses-cert: stamp GOLD 265D-D204-4152-4D34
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

// uses-cert: stamp GOLD FC79-6489-9F11-351C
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

// uses-cert: stamp GOLD 8002-E341-EE05-4D02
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

// uses-cert: stamp GOLD 9AA6-04A8-AE07-9761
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

// uses-cert: stamp GOLD B8CC-CB00-51E9-DBE0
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

// uses-cert: stamp GOLD A88B-2DEB-BF16-566F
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

// uses-cert: stamp GOLD 45C1-A5E9-F173-5301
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
// uses-cert: stamp GOLD AD76-C7DB-6746-3856
TEST_F(ServiceFixture, TheVersionIsPublished)
{
    ModuleModel model(bt1058_test::rightSettings(), Memory::Keeps,
                      bt1058_test::v212());
    startWith(model, bt1058_test::kSettleSteps);
    EXPECT_EQ(board_.cell.firmware(), "FSC-BT1058,V2.1.2,20260923");
}

/// Ten minutes of audio: few queries, no ping, and the diag check of the
/// module never leaves Passed.
// uses-cert: stamp GOLD 6499-0169-5399-C8A8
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
