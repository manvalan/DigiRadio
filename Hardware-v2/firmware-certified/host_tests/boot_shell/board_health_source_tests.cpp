// uses-cert: stamp-file GOLD 572F-A901-D520-AC1D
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

using boot::CardSlot;
using boot::HistoryError;
using boot::HistoryHealth;
using boot::InstallStage;
using boot::ResetKind;
using boot::SlotContent;
using boot_shell_test::FakeEspHttpApi;
using boot_shell_test::FakeHttpExchange;
using boot_shell_test::productionImage;

}  // namespace

/// The cells that other tasks write and the health card reads.
// uses-cert: stamp GOLD EB96-4622-AB56-BA1B
struct StatusCells {
    /// Where the maintenance BLE is.
    boot::BleStatusCell ble;
    /// Whether the start found credentials.
    boot::CredentialPresenceCell presence;
    boot::NetworkStackStatusCell stack;
    /// Where the installer of the recovery image is.
    boot::InstallStatusCell install;
};

/// Fixture: a board whose sources the tests drive. The slots are the real
/// slot table over the fake flash, so the slot facts read the flash.
// uses-cert: stamp GOLD D1E3-4E77-76A5-FD73
class BoardHealthFixture : public boot_shell_test::OtaFixture {
protected:
    /// Reads the health report of the board.
    // uses-cert: stamp GOLD 748D-5F4E-9AB3-5ACE
    boot::HealthReport report() const { return health_.report(); }

    /// Starts the HTTP server and expects success.
    // uses-cert: stamp GOLD AC3D-739E-3877-14D1
    void startServer() { ASSERT_TRUE(rig_.server.start().has_value()); }

    /// Serves one request to the health route, as a client would.
    // uses-cert: stamp GOLD 7F1C-C7D3-748E-190C
    void serveHealthRequest()
    {
        FakeHttpExchange exchange{std::string()};
        ASSERT_TRUE(rig_.http.deliver(boot::HttpMethod::Get, boot::kHealthPath,
                                  exchange)
                        .has_value());
    }

    /// Refreshes the slot facts and expects success.
    // uses-cert: stamp GOLD 2A78-7CB6-CE5F-A0C2
    void refreshSlots()
    {
        ASSERT_TRUE(health_.refreshSlotFacts().has_value());
    }

    /// Starts with a safe image on the other slot, seen by the boot scan.
    // uses-cert: stamp GOLD 5328-8B4F-F59F-3CF1
    void bootWithSafeSlot()
    {
        installSlot(boot_shell_test::kRunningSlotIndex, productionImage());
        installSlot(boot_shell_test::kOtherSlotIndex, safeImage());
        refreshSlots();
    }

    /// Publishes what the installer says, then reads the field of the card.
    // uses-cert: stamp GOLD 2781-2DBA-5D08-1D1D
    bool safeAfter(InstallStage stage, CardSlot slot)
    {
        cells_.install.set({.stage = stage, .last = {}, .slot = slot});
        return report().slot.safeAvailable;
    }

    /// Reads of the running slot during one refresh of the slot facts, with
    /// production running and the given image on the other slot.
    // uses-cert: stamp GOLD 127F-97A1-E4B6-28A4
    int runningReadsOfARefresh(std::vector<std::uint8_t> other)
    {
        const auto running = installSlot(boot_shell_test::kRunningSlotIndex,
                                         productionImage());
        installSlot(boot_shell_test::kOtherSlotIndex, std::move(other));
        int reads = 0;
        ota_.state.afterRead = [&reads, running](
                                   boot_shell::PartitionRef read,
                                   std::size_t /*offset*/) {
            reads += read == running ? 1 : 0;
        };
        refreshSlots();
        ota_.state.afterRead = nullptr;
        return reads;
    }

    /// Image that holds the safe marker, for the other slot.
    // uses-cert: stamp GOLD C4D0-3A87-7944-A349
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
                                  cells_.stack, cells_.install}};
};


/// The uptime in the report is the uptime of the clock.
// uses-cert: stamp GOLD C3C3-28FF-E4AA-7F41
TEST_F(BoardHealthFixture, UptimeComesFromTheClock)
{
    runtime_.clock.setUptime(boot_shell_test::kSampleUptime);
    EXPECT_EQ(report().snapshot.uptime,
              at(boot_shell_test::kSampleUptime));
}

/// The Wi-Fi flag follows the link of the station.
// uses-cert: stamp GOLD EA60-F421-C373-8944
TEST_F(BoardHealthFixture, WifiFlagFollowsTheStation)
{
    EXPECT_FALSE(report().snapshot.wifiConnected);
    runtime_.station.linkUp();
    EXPECT_TRUE(report().snapshot.wifiConnected);
    runtime_.station.linkDown();
    EXPECT_FALSE(report().snapshot.wifiConnected);
}

/// The HTTP flag is set only after the server has answered a request.
// uses-cert: stamp GOLD 9E9A-B91E-3F64-53B4
TEST_F(BoardHealthFixture, HttpFlagNeedsAServedRequest)
{
    startServer();
    EXPECT_FALSE(report().snapshot.httpResponding);
    serveHealthRequest();
    EXPECT_TRUE(report().snapshot.httpResponding);
}

/// A supervised task that has been silent past the timeout is stuck.
// uses-cert: stamp GOLD 0292-79FD-98C1-C2C4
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
// uses-cert: stamp GOLD 7F1C-C7D5-68CC-1B5F
TEST_F(BoardHealthFixture, FailedCounterWriteIsReported)
{
    EXPECT_EQ(report().snapshot.historyWrite, HistoryHealth::Ok);
    records_.history.failWrites();
    records_.history.setLastReset(ResetKind::Panic);
    records_.guard.recordBoot();
    EXPECT_EQ(report().snapshot.historyWrite, HistoryHealth::WriteFailed);
}

/// The reset cause and the abnormal count come from the reset history.
// uses-cert: stamp GOLD 0244-478E-02C2-3406
TEST_F(BoardHealthFixture, ResetAndCountComeFromTheHistory)
{
    records_.history.setLastReset(ResetKind::Watchdog);
    records_.history.setAbnormalCount(boot_shell_test::kStoredCount);
    EXPECT_EQ(report().reset, ResetKind::Watchdog);
    EXPECT_EQ(report().abnormalCount, boot_shell_test::kStoredCount);
}

/// Before the first refresh no slot is known: empty, and no safe slot.
// uses-cert: stamp GOLD E61D-952B-1E03-7596
TEST_F(BoardHealthFixture, SlotFactsAreEmptyBeforeTheFirstRefresh)
{
    EXPECT_EQ(report().slot.content, SlotContent::Empty);
    EXPECT_FALSE(report().slot.safeAvailable);
}

/// A production image on both slots: nothing safe is available.
// uses-cert: stamp GOLD 867D-E3C7-A62C-7F9D
TEST_F(BoardHealthFixture, RefreshSeesProductionAndNoSafeSlot)
{
    installSlot(boot_shell_test::kRunningSlotIndex, productionImage());
    installSlot(boot_shell_test::kOtherSlotIndex, productionImage());
    refreshSlots();
    EXPECT_EQ(report().slot.content, SlotContent::Production);
    EXPECT_FALSE(report().slot.safeAvailable);
}

/// A safe image on the other slot is reported as available.
// uses-cert: stamp GOLD 8F25-2526-B9D2-4CBE
TEST_F(BoardHealthFixture, RefreshSeesASafeSlotOnTheOtherSlot)
{
    installSlot(boot_shell_test::kRunningSlotIndex, productionImage());
    installSlot(boot_shell_test::kOtherSlotIndex, safeImage());
    refreshSlots();
    EXPECT_TRUE(report().slot.safeAvailable);
}

/// A refresh of the slot facts never reads the running slot, and the facts
/// stay as before: production running, no safe image (Verifica 1, PR 312).
// uses-cert: stamp GOLD 3CAA-E397-894C-B77D
TEST_F(BoardHealthFixture, RefreshWithoutSafeNeverReadsTheRunningSlot)
{
    EXPECT_EQ(runningReadsOfARefresh(productionImage()), 0);
    EXPECT_EQ(report().slot.content, SlotContent::Production);
    EXPECT_FALSE(report().slot.safeAvailable);
}

/// The same with a safe image on the other slot, which is still found.
// uses-cert: stamp GOLD D5AC-80E0-82CF-89BC
TEST_F(BoardHealthFixture, RefreshWithSafeNeverReadsTheRunningSlot)
{
    EXPECT_EQ(runningReadsOfARefresh(safeImage()), 0);
    EXPECT_EQ(report().slot.content, SlotContent::Production);
    EXPECT_TRUE(report().slot.safeAvailable);
}

/// Reading the report many times changes no state: the only calls it makes
/// are the reads of the reset cause, and no write reaches the history.
// uses-cert: stamp GOLD 5659-53B9-D56A-D33B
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
// uses-cert: stamp GOLD E8D3-F1FD-0B86-6D0F
TEST_F(BoardHealthFixture, ConfirmedComesFromTheValidImageState)
{
    image_.setState(boot::BootImageState::Valid);
    EXPECT_TRUE(report().confirmed);
}

/// An image awaiting its first confirm is not confirmed.
// uses-cert: stamp GOLD 09AE-DD84-8CD4-89F2
TEST_F(BoardHealthFixture, PendingVerifyIsNotConfirmed)
{
    image_.setState(boot::BootImageState::PendingVerify);
    EXPECT_FALSE(report().confirmed);
}

/// Any other state is not confirmed.
// uses-cert: stamp GOLD 6609-188A-8C74-251E
TEST_F(BoardHealthFixture, OtherStateIsNotConfirmed)
{
    image_.setState(boot::BootImageState::Other);
    EXPECT_FALSE(report().confirmed);
}

/// The guard's stable mark does not confirm the image: only the Valid state
/// does, so a stable mark alone leaves the report unconfirmed.
// uses-cert: stamp GOLD DF25-7D7E-8010-EB2F
TEST_F(BoardHealthFixture, StableMarkAloneDoesNotConfirm)
{
    image_.setState(boot::BootImageState::PendingVerify);
    static_cast<void>(records_.guard.onStable());
    EXPECT_FALSE(report().confirmed);
}

/// A counter that cannot be read is shown as no value, not as the limit.
// uses-cert: stamp GOLD 09E3-2296-428D-D665
TEST_F(BoardHealthFixture, UnreadableCounterShowsNoValue)
{
    records_.history.failReads();
    EXPECT_FALSE(report().abnormalCount.has_value());
}

/// Without any failed access of the boot history there is no history error.
// uses-cert: stamp GOLD 304B-0803-018C-2878
TEST_F(BoardHealthFixture, HistoryErrorIsNullWithoutFailure)
{
    records_.guard.recordBoot();
    EXPECT_FALSE(report().historyError.has_value());
}

/// A failed read of the counter at boot is reported as the read error.
// uses-cert: stamp GOLD FC49-BCF8-F7E1-E05E
TEST_F(BoardHealthFixture, FailedCounterReadIsReportedAsError)
{
    records_.history.failReads();
    records_.guard.recordBoot();
    EXPECT_EQ(report().historyError, HistoryError::ReadFailed);
}

/// A failed write of the counter at boot is reported as the write error.
// uses-cert: stamp GOLD EE58-4518-B13D-0260
TEST_F(BoardHealthFixture, FailedCounterWriteIsReportedAsError)
{
    records_.history.setLastReset(ResetKind::Panic);
    records_.history.failWrites();
    records_.guard.recordBoot();
    EXPECT_EQ(report().historyError, HistoryError::WriteFailed);
}

/// The joined node in the report comes from the roaming seam.
// uses-cert: stamp GOLD 1A9A-EA20-5098-5877
TEST_F(BoardHealthFixture, TheLinkComesFromTheRoamingSeam)
{
    EXPECT_FALSE(report().radio.link.has_value());
    roaming_.api.state.link = boot::LinkInfo{
        roam_test::kWeak, roam_test::kCurrent, roam_test::kChannel,
        roam_test::kSleep};
    ASSERT_TRUE(report().radio.link.has_value());
    EXPECT_EQ(report().radio.link->bssid, roam_test::kCurrent);
}

/// With the stack down the driver is not asked for the joined node.
// uses-cert: stamp GOLD F519-BB1F-5771-0E8B
TEST_F(BoardHealthFixture, TheLinkIsNotReadWithStackDown)
{
    roaming_.api.state.link = boot::LinkInfo{
        roam_test::kWeak, roam_test::kCurrent, roam_test::kChannel,
        roam_test::kSleep};
    cells_.stack.set(boot::NetworkStackStatus::Retrying);
    EXPECT_FALSE(report().radio.link.has_value());
    cells_.stack.set(boot::NetworkStackStatus::Failed);
    EXPECT_FALSE(report().radio.link.has_value());
}

/// The failures of the roaming service are in the report.
// uses-cert: stamp GOLD 6329-0639-E8B1-F925
TEST_F(BoardHealthFixture, TheRoamingFailureIsReported)
{
    roaming_.api.state.link = boot::LinkInfo{
        roam_test::kWeak, roam_test::kCurrent, roam_test::kChannel,
        roam_test::kSleep};
    roaming_.api.state.scanCode = boot_shell::kEspFail;
    roaming_.service.tick(at(roam_test::kStart));
    ASSERT_TRUE(report().radio.roam.lastError.has_value());
    EXPECT_EQ(*report().radio.roam.lastError, boot::BootError::ScanFailed);
}

/// The roaming part of the report is what the cell holds.
// uses-cert: stamp GOLD D382-843F-EC05-7B7B
TEST_F(BoardHealthFixture, RoamingStatsComeFromTheStatusCell)
{
    roaming_.status.publishRoaming(
        boot::RoamStats{2, boot::BootError::RoamFailed});
    EXPECT_EQ(report().radio.roam.moves, 2U);
    EXPECT_EQ(report().radio.roam.lastError, boot::BootError::RoamFailed);
}

/// The report carries the status the BLE service published.
// uses-cert: stamp GOLD DC69-40D2-2BE8-9951
TEST_F(BoardHealthFixture, BleStatusComesFromTheSharedCell)
{
    EXPECT_EQ(report().radio.ble, boot::BleStatus::NotStarted);
    cells_.ble.set(boot::BleStatus::RecordCorrupt);
    EXPECT_EQ(report().radio.ble, boot::BleStatus::RecordCorrupt);
    cells_.ble.countStackFailure();
    EXPECT_EQ(report().radio.bleFailuresInARow, 1U);
}

/// The report shows what the start published about the credentials.
// uses-cert: stamp GOLD 8EB8-6F05-03A5-B86F
TEST_F(BoardHealthFixture, CredentialPresenceComesFromTheCell)
{
    cells_.presence.set(boot::CredentialPresence::Missing);
    EXPECT_EQ(report().radio.credentials, boot::CredentialPresence::Missing);
}

/// The stack status on the card is the one the start published.
// uses-cert: stamp GOLD 3426-9446-9337-3BCA
TEST_F(BoardHealthFixture, StackStatusComesFromTheCell)
{
    cells_.stack.set(boot::NetworkStackStatus::Failed,
                     boot::StackAttempts{1});
    EXPECT_EQ(report().radio.stack.status, boot::NetworkStackStatus::Failed);
    EXPECT_EQ(report().radio.stack.attempts, boot::StackAttempts{1});
}

/// From the first erase on, the card no longer offers the image the boot
/// scan found, whatever was read of the slot before.
// uses-cert: stamp GOLD 44ED-3A6C-2C5B-BA66
TEST_F(BoardHealthFixture, TouchedSlotIsNotAvailableInTheSameBoot)
{
    bootWithSafeSlot();
    for (const InstallStage stage :
         {InstallStage::Erasing, InstallStage::Writing, InstallStage::Sealing,
          InstallStage::Checking, InstallStage::Recording,
          InstallStage::Restoring, InstallStage::Retrying}) {
        EXPECT_FALSE(safeAfter(stage, CardSlot::Unknown));
        EXPECT_FALSE(safeAfter(stage, CardSlot::Safe));
    }
}

/// A slot read without the recovery image is not available, at rest too.
// uses-cert: stamp GOLD 5A69-10CD-2F2E-A2F8
TEST_F(BoardHealthFixture, SlotReadWithoutSafeImageIsNotAvailable)
{
    bootWithSafeSlot();
    EXPECT_FALSE(safeAfter(InstallStage::Idle, CardSlot::Empty));
    EXPECT_FALSE(safeAfter(InstallStage::Failed, CardSlot::Empty));
    EXPECT_FALSE(safeAfter(InstallStage::Idle, CardSlot::Production));
}

/// The new image read back is offered, also where the boot found none.
// uses-cert: stamp GOLD B0F0-7B18-99EF-8E87
TEST_F(BoardHealthFixture, DoneAndReadBackIsAvailable)
{
    refreshSlots();
    EXPECT_TRUE(safeAfter(InstallStage::Done, CardSlot::Safe));
}

/// The old image written back and read is offered again.
// uses-cert: stamp GOLD F617-19D1-E29E-D39A
TEST_F(BoardHealthFixture, RestoredSafeImageIsAvailableAgain)
{
    bootWithSafeSlot();
    EXPECT_FALSE(safeAfter(InstallStage::Restoring, CardSlot::Unknown));
    EXPECT_TRUE(safeAfter(InstallStage::Failed, CardSlot::Safe));
}

/// An installer that read and touched nothing leaves the value of the boot.
// uses-cert: stamp GOLD D75D-AD4E-26C6-EE9F
TEST_F(BoardHealthFixture, InstallerThatNeverStartedKeepsTheBootValue)
{
    refreshSlots();
    EXPECT_FALSE(safeAfter(InstallStage::Idle, CardSlot::Unknown));
    bootWithSafeSlot();
    EXPECT_TRUE(safeAfter(InstallStage::Idle, CardSlot::Unknown));
    EXPECT_TRUE(safeAfter(InstallStage::Fetching, CardSlot::Unknown));
    EXPECT_TRUE(safeAfter(InstallStage::Verified, CardSlot::Unknown));
}
