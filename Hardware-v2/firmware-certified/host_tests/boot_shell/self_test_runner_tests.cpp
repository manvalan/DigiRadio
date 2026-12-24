// uses-cert: stamp-file GOLD D6A1-0CD9-1274-2AEE
/// @file
/// Host tests of the self-test runner: each of the six checks records the
/// outcome the board really shows, and a check that did not run stays NotRun.

#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/boot_confirm_policy.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "boot/self_test_report.hpp"
#include "board_rigs.hpp"
#include "boot_shell/health_probe.hpp"
#include "boot/ota_endpoint.hpp"
#include "boot_shell/http_server.hpp"
#include "boot_shell/idf_ota_sink.hpp"
#include "boot_shell/http_server.hpp"
#include "boot_shell/idf_ota_sink.hpp"
#include "boot_shell/self_test_runner.hpp"
#include "boot_shell/task_constants.hpp"
#include "fake_boot_parts.hpp"
#include "fake_esp_http_api.hpp"
#include "fake_esp_nvs_api.hpp"
#include "fake_timing_apis.hpp"
#include "../boot_core/fakes.hpp"
#include "shell_fixture.hpp"
#include "shell_test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// A duration of the tests.
using Delay = core::Delay<core::ms>;

using boot::CheckId;
using boot::CheckResult;
using boot_shell_test::FakeEspHttpApi;
using boot_shell_test::FakeEspNvsApi;
using boot_shell_test::FakeHttpExchange;

/// The hour matured and the consent given: only the checks can hold back.
constexpr boot::ConfirmEvidence kAllGiven{boot::kConfirmAnalogWindow,
                                          boot::ConfirmConsent::Granted,
                                          boot::ConsentScope::Trial,
                                          boot::StableWrite::Recorded};

}  // namespace

/// Fixture: the runner over fake sources, with a real HTTP server, probe,
/// monitor and slot table, so that every check reads a real condition.
// uses-cert: stamp GOLD 8093-CBF6-0973-DB9D
class SelfTestRunnerFixture : public boot_shell_test::OtaFixture {
protected:
    /// Outcome the runner recorded for the check.
    // uses-cert: stamp GOLD 40E1-862C-DD72-A43B
    CheckResult resultOf(CheckId check) const
    {
        return runner_.report().result(check);
    }

    /// Starts the HTTP server and expects success.
    // uses-cert: stamp GOLD 7D40-6510-DD9B-CEFF
    void startServer() { ASSERT_TRUE(rig_.server.start().has_value()); }

    /// Runs this boot's guard decision with a counter write that succeeds,
    /// as the start order does before the boot checks.
    // uses-cert: stamp GOLD C50F-1355-AAA1-DD3D
    void recordBootWithWrite()
    {
        records_.history.setLastReset(boot::ResetKind::Panic);
        records_.guard.recordBoot();
    }

    /// Installs a safe image on the other slot, as the safe build leaves it.
    // uses-cert: stamp GOLD 1E39-FF24-36AE-96FA
    void installSafeSlot()
    {
        installSlot(boot_shell_test::kOtherSlotIndex,
                    boot_shell_test::imageWithMarkerAt(
                        boot_shell_test::kMarkerMidOffset));
    }

    /// Expects that no NVS value was stored or namespace opened for writing,
    /// and that no OTA write or board change reached the flash.
    // uses-cert: stamp GOLD 2314-2EAA-8051-7B71
    void expectNothingWritten() const
    {
        EXPECT_EQ(runtime_.nvs.state.counts.writes, 0);
        EXPECT_EQ(ota_.state.calls.begins, 0);
        EXPECT_EQ(ota_.state.calls.ends, 0);
        EXPECT_EQ(ota_.state.calls.setBoots, 0);
        EXPECT_EQ(ota_.state.calls.markValids, 0);
        EXPECT_EQ(ota_.state.calls.markInvalids, 0);
    }

    boot_shell_test::ServerRig rig_{ota_, table_};
    boot_shell_test::RecordRig records_;
    boot_shell_test::RuntimeRig runtime_;
    boot_shell::HealthProbe probe_{rig_.http};
    boot_shell::SelfTestRunner runner_{boot_shell::SelfTestInputs{
        runtime_.nvs, runtime_.station, probe_, runtime_.monitor,
        runtime_.clock, records_.guard, table_}};
};

/// Before any run, every check reports NotRun, which counts as failed.
// uses-cert: stamp GOLD 533B-A84D-8137-8BDD
TEST_F(SelfTestRunnerFixture, EveryCheckIsNotRunBeforeARun)
{
    for (std::size_t index = 0; index < boot::kCheckCount; ++index) {
        EXPECT_EQ(resultOf(static_cast<CheckId>(index)), CheckResult::NotRun);
    }
}

/// On a healthy board the boot checks pass.
// uses-cert: stamp GOLD 3C2E-7474-D936-80D4
TEST_F(SelfTestRunnerFixture, HealthyBoardPassesTheBootChecks)
{
    installSafeSlot();
    recordBootWithWrite();
    runner_.runBootChecks();
    EXPECT_EQ(resultOf(CheckId::Nvs), CheckResult::Passed);
    EXPECT_EQ(resultOf(CheckId::GuardWrite), CheckResult::Passed);
    EXPECT_EQ(resultOf(CheckId::SafeSlotPresent), CheckResult::Passed);
}

/// The boot checks leave the live checks NotRun.
// uses-cert: stamp GOLD 261C-C352-6504-554A
TEST_F(SelfTestRunnerFixture, BootChecksDoNotRunTheLiveChecks)
{
    installSafeSlot();
    runner_.runBootChecks();
    EXPECT_EQ(resultOf(CheckId::Wifi), CheckResult::NotRun);
    EXPECT_EQ(resultOf(CheckId::HttpLoopback), CheckResult::NotRun);
    EXPECT_EQ(resultOf(CheckId::TaskHeartbeat), CheckResult::NotRun);
}

/// A storage that refuses to open fails the NVS check.
// uses-cert: stamp GOLD 4C4C-B5B0-8680-035E
TEST_F(SelfTestRunnerFixture, NvsOpenFailureFailsTheNvsCheck)
{
    runtime_.nvs.state.faults.open = boot_shell_test::kEspErrNvsFailed;
    runner_.runBootChecks();
    EXPECT_EQ(resultOf(CheckId::Nvs), CheckResult::Failed);
}

/// A failed counter write fails the guard check.
// uses-cert: stamp GOLD 2759-E5B4-42D7-14EA
TEST_F(SelfTestRunnerFixture, FailedCounterWriteFailsTheGuardCheck)
{
    records_.history.failWrites();
    records_.history.setLastReset(boot::ResetKind::Panic);
    records_.guard.recordBoot();
    runner_.runBootChecks();
    EXPECT_EQ(resultOf(CheckId::GuardWrite), CheckResult::Failed);
}

/// Without a boot record, the guard check has no proof of a write yet.
// uses-cert: stamp GOLD 1183-5983-AE4A-0E6F
TEST_F(SelfTestRunnerFixture, GuardWriteIsNotRunWithoutABootRecord)
{
    installSafeSlot();
    runner_.runBootChecks();
    EXPECT_EQ(resultOf(CheckId::GuardWrite), CheckResult::NotRun);
}

/// A boot after a normal reset still stores the unchanged counter, so the
/// guard check passes. Updated by the Architect's decision that every boot
/// writes the counter; the earlier version expected NotRun here.
// uses-cert: stamp GOLD 6C8E-B556-A9F8-4028
TEST_F(SelfTestRunnerFixture, NormalBootRewritesTheCounterPassesGuardWrite)
{
    installSafeSlot();
    records_.history.setLastReset(boot::ResetKind::Software);
    records_.guard.recordBoot();
    runner_.runBootChecks();
    EXPECT_EQ(resultOf(CheckId::GuardWrite), CheckResult::Passed);
}

/// Without a safe image, the safe-slot check waits during the stability
/// window: the image may still be placed there.
// uses-cert: stamp GOLD 4F21-218A-6CE7-C6A0
TEST_F(SelfTestRunnerFixture, MissingSafeSlotIsNotRunInsideTheWindow)
{
    runtime_.clock.setUptime(boot::kSafeSlotGrace - Delay{1});
    runner_.runBootChecks();
    EXPECT_EQ(resultOf(CheckId::SafeSlotPresent), CheckResult::NotRun);
}

/// Without a safe image once the window has passed, the check fails.
// uses-cert: stamp GOLD DD90-AE57-263B-434B
TEST_F(SelfTestRunnerFixture, MissingSafeSlotFailsAfterTheWindow)
{
    runtime_.clock.setUptime(boot::kSafeSlotGrace);
    runner_.runBootChecks();
    EXPECT_EQ(resultOf(CheckId::SafeSlotPresent), CheckResult::Failed);
}

/// A safe image present passes the check whatever the uptime.
// uses-cert: stamp GOLD 7255-F30B-3E2A-D0BC
TEST_F(SelfTestRunnerFixture, SafeSlotPassesAfterTheWindowWhenPresent)
{
    installSafeSlot();
    runtime_.clock.setUptime(boot::kSafeSlotGrace + Delay{1});
    runner_.runBootChecks();
    EXPECT_EQ(resultOf(CheckId::SafeSlotPresent), CheckResult::Passed);
}

/// A NotRun check keeps a mature, healthy image from being confirmed: only
/// the other checks are passed here, the safe slot is still NotRun.
// uses-cert: stamp GOLD 9D8D-B270-8248-8983
TEST_F(SelfTestRunnerFixture, NotRunSafeSlotKeepsTheImageUnconfirmed)
{
    recordBootWithWrite();
    runtime_.station.linkUp();
    startServer();
    runtime_.clock.setUptime(boot::kSafeSlotGrace - Delay{1});
    runner_.runBootChecks();
    runner_.runLiveChecks();
    const boot::BootConfirmPolicy policy{boot::kConfirmAnalogWindow};
    const boot::HealthSnapshot mature{
        .uptime = at(boot::kSafeSlotGrace),
        .wifiConnected = true,
        .httpResponding = true,
        .taskStuck = false,
        .historyWrite = boot::HistoryHealth::Ok};
    EXPECT_EQ(policy.evaluate(mature, runner_.report(), kAllGiven),
              boot::ConfirmDecision::Wait);
}

/// With the link up and the server answering, the live checks pass.
// uses-cert: stamp GOLD 6409-6303-5ABF-445F
TEST_F(SelfTestRunnerFixture, LiveChecksPassWithLinkAndServer)
{
    runtime_.station.linkUp();
    startServer();
    runner_.runLiveChecks();
    EXPECT_EQ(resultOf(CheckId::Wifi), CheckResult::Passed);
    EXPECT_EQ(resultOf(CheckId::HttpLoopback), CheckResult::Passed);
    EXPECT_EQ(resultOf(CheckId::TaskHeartbeat), CheckResult::Passed);
}

/// A link that is not up yet is NotRun, so the image waits instead of being
/// rejected while the station is still joining.
// uses-cert: stamp GOLD 9701-786F-AEDC-51D6
TEST_F(SelfTestRunnerFixture, LinkDownIsNotRunNotFailed)
{
    startServer();
    runner_.runLiveChecks();
    EXPECT_EQ(resultOf(CheckId::Wifi), CheckResult::NotRun);
}

/// A server that does not listen yet leaves the loopback check NotRun.
// uses-cert: stamp GOLD 7903-1006-C3F6-8BD9
TEST_F(SelfTestRunnerFixture, ServerNotListeningIsNotRunNotFailed)
{
    runtime_.station.linkUp();
    runner_.runLiveChecks();
    EXPECT_EQ(resultOf(CheckId::HttpLoopback), CheckResult::NotRun);
}

/// A supervised task that has stopped fails the heartbeat check.
// uses-cert: stamp GOLD C36D-883A-13BC-0F70
TEST_F(SelfTestRunnerFixture, StuckTaskFailsTheHeartbeatCheck)
{
    ASSERT_TRUE(runtime_.monitor.registerTask(boot_shell::kConfirmTaskId,
                                              at(Delay{0}))
                    .has_value());
    runtime_.clock.setUptime(boot::kHeartbeatTimeout + Delay{1});
    runner_.runLiveChecks();
    EXPECT_EQ(resultOf(CheckId::TaskHeartbeat), CheckResult::Failed);
}

/// A later run replaces the outcome of an earlier one.
// uses-cert: stamp GOLD 4048-688F-3144-837A
TEST_F(SelfTestRunnerFixture, ALaterRunReplacesTheEarlierOutcome)
{
    runtime_.station.linkUp();
    runner_.runLiveChecks();
    EXPECT_EQ(resultOf(CheckId::Wifi), CheckResult::Passed);
    runtime_.station.linkDown();
    runner_.runLiveChecks();
    EXPECT_EQ(resultOf(CheckId::Wifi), CheckResult::NotRun);
}

/// The safe-slot check waits inside the window and fails at the window, when
/// the rechecks run at the uptime of each confirm period.
// uses-cert: stamp GOLD 6FAF-F060-EBF4-0774
TEST_F(SelfTestRunnerFixture, MissingSafeSlotFailsOnTheRecheckAtTheWindow)
{
    runtime_.clock.setUptime(boot::kSafeSlotGrace - Delay{1});
    runner_.recheck();
    EXPECT_EQ(resultOf(CheckId::SafeSlotPresent), CheckResult::NotRun);
    runtime_.clock.setUptime(boot::kSafeSlotGrace);
    runner_.recheck();
    EXPECT_EQ(resultOf(CheckId::SafeSlotPresent), CheckResult::Failed);
}

/// A safe image placed after a NotRun recheck passes the next recheck.
// uses-cert: stamp GOLD 6C85-6EBC-814F-088D
TEST_F(SelfTestRunnerFixture, SafeSlotPassesOnARecheckOnceInstalled)
{
    runtime_.clock.setUptime(boot::kSafeSlotGrace - Delay{1});
    runner_.recheck();
    installSafeSlot();
    runner_.recheck();
    EXPECT_EQ(resultOf(CheckId::SafeSlotPresent), CheckResult::Passed);
}

/// A Failed check stays Failed on later rechecks, even when its fault is gone:
/// a fault is never cleared inside the confirm cycle.
// uses-cert: stamp GOLD D72B-D148-5F0C-B6E2
TEST_F(SelfTestRunnerFixture, FailedSafeSlotStaysFailedOnLaterRechecks)
{
    runtime_.clock.setUptime(boot::kSafeSlotGrace);
    runner_.recheck();
    installSafeSlot();
    runtime_.clock.setUptime(boot::kSafeSlotGrace
                            + boot::kConfirmPoll);
    runner_.recheck();
    EXPECT_EQ(resultOf(CheckId::SafeSlotPresent), CheckResult::Failed);
}

/// A supervised task that beats again does not clear its Failed check.
// uses-cert: stamp GOLD 5686-EB5B-05FD-3DF8
TEST_F(SelfTestRunnerFixture, FailedHeartbeatStaysFailedAfterTheTaskBeatsAgain)
{
    ASSERT_TRUE(runtime_.monitor.registerTask(boot_shell::kConfirmTaskId,
                                              at(Delay{0}))
                    .has_value());
    runtime_.clock.setUptime(boot::kHeartbeatTimeout + Delay{1});
    runner_.recheck();
    ASSERT_EQ(resultOf(CheckId::TaskHeartbeat), CheckResult::Failed);
    ASSERT_TRUE(runtime_.monitor
                    .beat(boot_shell::kConfirmTaskId, runtime_.clock.now())
                    .has_value());
    runner_.recheck();
    EXPECT_EQ(resultOf(CheckId::TaskHeartbeat), CheckResult::Failed);
}

/// A Failed check keeps the image rejected at any later uptime, however
/// healthy the rest of the board is: the policy never confirms it.
// uses-cert: stamp GOLD E56E-5D09-7233-35C8
TEST_F(SelfTestRunnerFixture, AFailedCheckNeverLetsTheImageBeConfirmed)
{
    runtime_.clock.setUptime(boot::kSafeSlotGrace);
    runner_.recheck();
    installSafeSlot();
    runtime_.station.linkUp();
    startServer();
    runtime_.clock.setUptime(boot::kSafeSlotGrace + boot::kConfirmPoll);
    runner_.recheck();
    const boot::BootConfirmPolicy policy{boot::kConfirmAnalogWindow};
    const boot::HealthSnapshot mature{
        .uptime = at(boot::kSafeSlotGrace + boot::kConfirmPoll),
        .wifiConnected = true,
        .httpResponding = true,
        .taskStuck = false,
        .historyWrite = boot::HistoryHealth::Ok};
    EXPECT_EQ(policy.evaluate(mature, runner_.report(), kAllGiven),
              boot::ConfirmDecision::Reject);
}

/// The boot checks open the guard's namespace read-only: the storage is
/// proved without a value being written to it.
// uses-cert: stamp GOLD 759B-2A2F-DE79-7233
TEST_F(SelfTestRunnerFixture, BootChecksWriteNothingToNvs)
{
    installSafeSlot();
    runner_.runBootChecks();
    expectNothingWritten();
}

/// A recheck only reads: at every uptime, with or without a safe image, no
/// NVS value is written and no flash partition is written or changed.
// uses-cert: stamp GOLD 0ACD-9D4D-52A3-1461
TEST_F(SelfTestRunnerFixture, RecheckNeverWritesNvsOrFlash)
{
    recordBootWithWrite();
    runtime_.station.linkUp();
    startServer();
    runner_.runBootChecks();
    runner_.recheck();
    runtime_.clock.setUptime(boot::kSafeSlotGrace);
    runner_.recheck();
    installSafeSlot();
    runner_.recheck();
    expectNothingWritten();
}

/// A safe image found once is kept: a later recheck does not need to read
/// the flash again, so a flash read failure does not take the check back.
// uses-cert: stamp GOLD 945A-B91B-4753-C1A2
TEST_F(SelfTestRunnerFixture, AFoundSafeImageIsKeptWithoutRereadingTheFlash)
{
    installSafeSlot();
    runner_.runBootChecks();
    ota_.state.partitionFaults.describe = boot_shell_test::kEspErrFlashFailed;
    runner_.recheck();
    EXPECT_EQ(resultOf(CheckId::SafeSlotPresent), CheckResult::Passed);
}

/// No run of the cap 1 checks records Peripherals: only the peripheral
/// registry does, so the cap 1 runner alone never passes as a whole.
// uses-cert: stamp GOLD 77DB-6081-D323-04DD
TEST_F(SelfTestRunnerFixture, PeripheralsIsNeverRecordedByTheRunner)
{
    installSafeSlot();
    recordBootWithWrite();
    runtime_.station.linkUp();
    startServer();
    runner_.runBootChecks();
    runner_.runLiveChecks();
    runner_.recheck();
    EXPECT_EQ(resultOf(CheckId::Peripherals), CheckResult::NotRun);
    EXPECT_FALSE(runner_.report().allPassed());
}
