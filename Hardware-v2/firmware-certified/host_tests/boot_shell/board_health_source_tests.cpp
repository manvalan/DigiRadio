// uses-cert: stamp-file GOLD 1A62-FC57-1446-28C0
/// @file
/// Host tests of the board health source: every field of the report comes
/// from its live or recorded source, and a read changes nothing.

#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "../boot_core/fakes.hpp"
#include "../boot_core/fake_boot_state_query.hpp"
#include "../boot_core/fakes_io.hpp"
#include "boot/boot_constants.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "board_rigs.hpp"
#include "boot_shell/board_health_source.hpp"
#include "boot/ota_endpoint.hpp"
#include "boot_shell/http_server.hpp"
#include "boot_shell/idf_ota_sink.hpp"
#include "boot_shell/task_constants.hpp"
#include "fake_boot_parts.hpp"
#include "../boot_core/roam_test_constants.hpp"
#include "fake_esp_http_api.hpp"
#include "roaming_rig.hpp"
#include "fake_timing_apis.hpp"
#include "shell_fixture.hpp"
#include "shell_test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

using boot::HistoryError;
using boot::HistoryHealth;
using boot::ResetKind;
using boot::SlotContent;
using boot_shell_test::FakeEspHttpApi;
using boot_shell_test::FakeHttpExchange;
using boot_shell_test::productionImage;

}  // namespace

/// The cells that other tasks write and the health card reads.
// uses-cert: stamp GOLD 8C40-B335-E03B-8544
struct StatusCells {
    /// Where the maintenance BLE is.
    boot::BleStatusCell ble;
    /// Whether the start found credentials.
    boot::CredentialPresenceCell presence;
    boot::NetworkStackStatusCell stack;
};

/// Fixture: a board whose sources the tests drive. The slots are the real
/// slot table over the fake flash, so the slot facts read the flash.
// uses-cert: stamp GOLD 6B94-C01A-C05B-F3DB
class BoardHealthFixture : public boot_shell_test::OtaFixture {
protected:
    /// Reads the health report of the board.
    // uses-cert: stamp GOLD 8D8C-EB98-AB8C-4EA9
    boot::HealthReport report() const { return health_.report(); }

    /// Starts the HTTP server and expects success.
    // uses-cert: stamp GOLD 3C63-610E-30DA-7329
    void startServer() { ASSERT_TRUE(rig_.server.start().has_value()); }

    /// Serves one request to the health route, as a client would.
    // uses-cert: stamp GOLD F6BA-29F7-BDF7-6ABB
    void serveHealthRequest()
    {
        FakeHttpExchange exchange{std::string()};
        ASSERT_TRUE(rig_.http.deliver(boot::HttpMethod::Get, boot::kHealthPath,
                                  exchange)
                        .has_value());
    }

    /// Refreshes the slot facts and expects success.
    // uses-cert: stamp GOLD AB24-F0B2-1469-2345
    void refreshSlots()
    {
        ASSERT_TRUE(health_.refreshSlotFacts().has_value());
    }

    /// Image that holds the safe marker, for the other slot.
    // uses-cert: stamp GOLD BBEE-3124-D203-D1D3
    static std::vector<std::uint8_t> safeImage()
    {
        return boot_shell_test::imageWithMarkerAt(
            boot_shell_test::kMarkerMidOffset);
    }

    boot_shell_test::ServerRig rig_{ota_, table_};
    boot_shell_test::RecordRig records_;
    boot_shell_test::RuntimeRig runtime_;
    fakes::FakeBootStateQuery image_;
    boot_shell_test::RoamingRig roaming_;
    StatusCells cells_;
    boot_shell::BoardHealthSource health_{
        boot_shell::LiveSources{runtime_.clock, runtime_.station,
                                rig_.server, runtime_.monitor,
                                roaming_.radio, roaming_.status,
                                cells_.ble},
        boot_shell::RecordSources{records_.guard, records_.history,
                                  table_, image_, cells_.presence,
                                  cells_.stack}};
};


/// The uptime in the report is the uptime of the clock.
// uses-cert: stamp GOLD C43B-7087-B622-AAC6
TEST_F(BoardHealthFixture, UptimeComesFromTheClock)
{
    runtime_.clock.setUptime(boot_shell_test::kSampleUptime);
    EXPECT_EQ(report().snapshot.uptime,
              at(boot_shell_test::kSampleUptime));
}

/// The Wi-Fi flag follows the link of the station.
// uses-cert: stamp GOLD 79F6-55E9-3395-67EC
TEST_F(BoardHealthFixture, WifiFlagFollowsTheStation)
{
    EXPECT_FALSE(report().snapshot.wifiConnected);
    runtime_.station.linkUp();
    EXPECT_TRUE(report().snapshot.wifiConnected);
    runtime_.station.linkDown();
    EXPECT_FALSE(report().snapshot.wifiConnected);
}

/// The HTTP flag is set only after the server has answered a request.
// uses-cert: stamp GOLD F417-2357-F1C9-81CE
TEST_F(BoardHealthFixture, HttpFlagNeedsAServedRequest)
{
    startServer();
    EXPECT_FALSE(report().snapshot.httpResponding);
    serveHealthRequest();
    EXPECT_TRUE(report().snapshot.httpResponding);
}

/// A supervised task that has been silent past the timeout is stuck.
// uses-cert: stamp GOLD B010-57BC-4D92-3D98
TEST_F(BoardHealthFixture, StuckTaskComesFromTheMonitor)
{
    ASSERT_TRUE(runtime_.monitor.registerTask(boot_shell::kConfirmTaskId,
                                  at(core::Delay<core::ms>{0}))
                    .has_value());
    runtime_.clock.setUptime(boot::kHeartbeatTimeout);
    EXPECT_FALSE(report().snapshot.taskStuck);
    runtime_.clock.setUptime(boot::kHeartbeatTimeout +
                             core::Delay<core::ms>{1});
    EXPECT_TRUE(report().snapshot.taskStuck);
}

/// A failed write of the counter shows in the history flag of the report.
// uses-cert: stamp GOLD 5AF3-E855-7433-92EC
TEST_F(BoardHealthFixture, FailedCounterWriteIsReported)
{
    EXPECT_EQ(report().snapshot.historyWrite, HistoryHealth::Ok);
    records_.history.failWrites();
    records_.history.setLastReset(ResetKind::Panic);
    records_.guard.recordBoot();
    EXPECT_EQ(report().snapshot.historyWrite, HistoryHealth::WriteFailed);
}

/// The reset cause and the abnormal count come from the reset history.
// uses-cert: stamp GOLD B0C3-1234-8D2C-E333
TEST_F(BoardHealthFixture, ResetAndCountComeFromTheHistory)
{
    records_.history.setLastReset(ResetKind::Watchdog);
    records_.history.setAbnormalCount(boot_shell_test::kStoredCount);
    EXPECT_EQ(report().reset, ResetKind::Watchdog);
    EXPECT_EQ(report().abnormalCount, boot_shell_test::kStoredCount);
}

/// Before the first refresh no slot is known: empty, and no safe slot.
// uses-cert: stamp GOLD A3EF-9055-34AC-1DB8
TEST_F(BoardHealthFixture, SlotFactsAreEmptyBeforeTheFirstRefresh)
{
    EXPECT_EQ(report().slot.content, SlotContent::Empty);
    EXPECT_FALSE(report().slot.safeAvailable);
}

/// A production image on both slots: nothing safe is available.
// uses-cert: stamp GOLD AF8C-4CFB-4892-C788
TEST_F(BoardHealthFixture, RefreshSeesProductionAndNoSafeSlot)
{
    installSlot(boot_shell_test::kRunningSlotIndex, productionImage());
    installSlot(boot_shell_test::kOtherSlotIndex, productionImage());
    refreshSlots();
    EXPECT_EQ(report().slot.content, SlotContent::Production);
    EXPECT_FALSE(report().slot.safeAvailable);
}

/// A safe image on the other slot is reported as available.
// uses-cert: stamp GOLD CD27-D70A-BE28-19EE
TEST_F(BoardHealthFixture, RefreshSeesASafeSlotOnTheOtherSlot)
{
    installSlot(boot_shell_test::kRunningSlotIndex, productionImage());
    installSlot(boot_shell_test::kOtherSlotIndex, safeImage());
    refreshSlots();
    EXPECT_TRUE(report().slot.safeAvailable);
}

/// Reading the report many times changes no state: the only calls it makes
/// are the reads of the reset cause, and no write reaches the history.
// uses-cert: stamp GOLD B4C3-140E-1581-2646
TEST_F(BoardHealthFixture, ReportIsAReadThatChangesNothing)
{
    for (std::size_t read = 0; read < boot_shell_test::kRepeatedProbes;
         ++read) {
        static_cast<void>(report());
    }
    EXPECT_EQ(records_.log.calls().size(),
              boot_shell_test::kRepeatedProbes);
    EXPECT_FALSE(report().confirmed);
}

/// The report says the image is confirmed exactly when its boot state is
/// Valid.
// uses-cert: stamp GOLD E062-38F8-4A80-8D60
TEST_F(BoardHealthFixture, ConfirmedComesFromTheValidImageState)
{
    image_.setState(boot::BootImageState::Valid);
    EXPECT_TRUE(report().confirmed);
}

/// An image awaiting its first confirm is not confirmed.
// uses-cert: stamp GOLD BB71-9DFC-A0F2-6107
TEST_F(BoardHealthFixture, PendingVerifyIsNotConfirmed)
{
    image_.setState(boot::BootImageState::PendingVerify);
    EXPECT_FALSE(report().confirmed);
}

/// Any other state is not confirmed.
// uses-cert: stamp GOLD A2B8-6C76-F197-C0A3
TEST_F(BoardHealthFixture, OtherStateIsNotConfirmed)
{
    image_.setState(boot::BootImageState::Other);
    EXPECT_FALSE(report().confirmed);
}

/// The guard's stable mark does not confirm the image: only the Valid state
/// does, so a stable mark alone leaves the report unconfirmed.
// uses-cert: stamp GOLD 9E62-4442-3EBA-E1CA
TEST_F(BoardHealthFixture, StableMarkAloneDoesNotConfirm)
{
    image_.setState(boot::BootImageState::PendingVerify);
    static_cast<void>(records_.guard.onStable());
    EXPECT_FALSE(report().confirmed);
}

/// A counter that cannot be read is shown as no value, not as the limit.
// uses-cert: stamp GOLD C6F1-FA1C-0FA7-0C58
TEST_F(BoardHealthFixture, UnreadableCounterShowsNoValue)
{
    records_.history.failReads();
    EXPECT_FALSE(report().abnormalCount.has_value());
}

/// Without any failed access of the boot history there is no history error.
// uses-cert: stamp GOLD 6B78-E45C-743C-01EF
TEST_F(BoardHealthFixture, HistoryErrorIsNullWithoutFailure)
{
    records_.guard.recordBoot();
    EXPECT_FALSE(report().historyError.has_value());
}

/// A failed read of the counter at boot is reported as the read error.
// uses-cert: stamp GOLD 682F-FC69-7445-2545
TEST_F(BoardHealthFixture, FailedCounterReadIsReportedAsError)
{
    records_.history.failReads();
    records_.guard.recordBoot();
    EXPECT_EQ(report().historyError, HistoryError::ReadFailed);
}

/// A failed write of the counter at boot is reported as the write error.
// uses-cert: stamp GOLD 8921-4DFB-2914-C364
TEST_F(BoardHealthFixture, FailedCounterWriteIsReportedAsError)
{
    records_.history.setLastReset(ResetKind::Panic);
    records_.history.failWrites();
    records_.guard.recordBoot();
    EXPECT_EQ(report().historyError, HistoryError::WriteFailed);
}

/// The joined node in the report comes from the roaming seam.
// uses-cert: stamp GOLD 4572-6C02-CEAF-8AC1
TEST_F(BoardHealthFixture, TheLinkComesFromTheRoamingSeam)
{
    EXPECT_FALSE(report().radio.link.has_value());
    roaming_.api.state.link = boot::LinkInfo{
        roam_test::kWeak, roam_test::kCurrent, roam_test::kChannel};
    ASSERT_TRUE(report().radio.link.has_value());
    EXPECT_EQ(report().radio.link->bssid, roam_test::kCurrent);
}

/// The failures of the roaming service are in the report.
// uses-cert: stamp GOLD 0EBC-5ABB-6B3B-812F
TEST_F(BoardHealthFixture, TheRoamingFailureIsReported)
{
    roaming_.api.state.link = boot::LinkInfo{
        roam_test::kWeak, roam_test::kCurrent, roam_test::kChannel};
    roaming_.api.state.scanCode = boot_shell::kEspFail;
    roaming_.service.tick(at(roam_test::kStart));
    ASSERT_TRUE(report().radio.roam.lastError.has_value());
    EXPECT_EQ(*report().radio.roam.lastError, boot::BootError::ScanFailed);
}

/// The roaming part of the report is what the cell holds.
// uses-cert: stamp GOLD 7FDF-FD2C-B4C3-A1F7
TEST_F(BoardHealthFixture, RoamingStatsComeFromTheStatusCell)
{
    roaming_.status.publishRoaming(
        boot::RoamStats{2, boot::BootError::RoamFailed});
    EXPECT_EQ(report().radio.roam.moves, 2U);
    EXPECT_EQ(report().radio.roam.lastError, boot::BootError::RoamFailed);
}

/// The report carries the status the BLE service published.
// uses-cert: stamp GOLD EBE1-2D17-21EB-C6DF
TEST_F(BoardHealthFixture, BleStatusComesFromTheSharedCell)
{
    EXPECT_EQ(report().radio.ble, boot::BleStatus::NotStarted);
    cells_.ble.set(boot::BleStatus::RecordCorrupt);
    EXPECT_EQ(report().radio.ble, boot::BleStatus::RecordCorrupt);
    cells_.ble.countStackFailure();
    EXPECT_EQ(report().radio.bleFailuresInARow, 1U);
}

/// The report shows what the start published about the credentials.
// uses-cert: stamp GOLD C096-37F7-C5E0-41D5
TEST_F(BoardHealthFixture, CredentialPresenceComesFromTheCell)
{
    cells_.presence.set(boot::CredentialPresence::Missing);
    EXPECT_EQ(report().radio.credentials, boot::CredentialPresence::Missing);
}

/// The stack status on the card is the one the start published.
// uses-cert: stamp GOLD BE88-32AC-7C9A-9098
TEST_F(BoardHealthFixture, StackStatusComesFromTheCell)
{
    cells_.stack.set(boot::NetworkStackStatus::Failed);
    EXPECT_EQ(report().radio.stack, boot::NetworkStackStatus::Failed);
}
