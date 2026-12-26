// uses-cert: stamp-file GOLD 9DA9-3ED6-2EF8-7349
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
// uses-cert: stamp GOLD 383D-9482-5F7E-F16E
class SelfTestRunnerFixture : public boot_shell_test::OtaFixture {
protected:
    /// Outcome the runner recorded for the check.
    // uses-cert: stamp GOLD FC14-5615-DFDE-BA58
    CheckResult resultOf(CheckId check) const
    {
        return runner_.report().result(check);
    }

    /// Starts the HTTP server and expects success.
    // uses-cert: stamp GOLD 4E36-EBF1-2B9A-807F
    void startServer() { ASSERT_TRUE(rig_.server.start().has_value()); }

    /// Runs this boot's guard decision with a counter write that succeeds,
    /// as the start order does before the boot checks.
    // uses-cert: stamp GOLD DB0E-D360-9CCE-1198
    void recordBootWithWrite()
    {
        records_.history.setLastReset(boot::ResetKind::Panic);
        records_.guard.recordBoot();
    }

    /// Installs a safe image on the other slot, as the safe build leaves it.
    // uses-cert: stamp GOLD BBE4-9E17-9842-45B8
    void installSafeSlot()
    {
        installSlot(boot_shell_test::kOtherSlotIndex,
                    boot_shell_test::imageWithMarkerAt(
                        boot_shell_test::kMarkerMidOffset));
    }

    /// Expects that no NVS value was stored or namespace opened for writing,
    /// and that no OTA write or board change reached the flash.
    // uses-cert: stamp GOLD 6F2C-968A-B54D-1AEC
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
        runtime_.nvs, runtime_.station,
        {probe_, boot::NetworkUpGate{runtime_.network}}, runtime_.monitor,
        runtime_.clock, records_.guard, {table_, records_.install}}};
};

/// Before any run, every check reports NotRun, which counts as failed.
// uses-cert: stamp GOLD F57B-0805-72F5-79C6
TEST_F(SelfTestRunnerFixture, EveryCheckIsNotRunBeforeARun)
{
    for (std::size_t index = 0; index < boot::kCheckCount; ++index) {
        EXPECT_EQ(resultOf(static_cast<CheckId>(index)), CheckResult::NotRun);
    }
}

/// On a healthy board the boot checks pass.
// uses-cert: stamp GOLD 1AD4-1F10-0AB4-FA05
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
// uses-cert: stamp GOLD 8CAC-12A2-8009-580C
TEST_F(SelfTestRunnerFixture, BootChecksDoNotRunTheLiveChecks)
{
    installSafeSlot();
    runner_.runBootChecks();
    EXPECT_EQ(resultOf(CheckId::Wifi), CheckResult::NotRun);
    EXPECT_EQ(resultOf(CheckId::HttpLoopback), CheckResult::NotRun);
    EXPECT_EQ(resultOf(CheckId::TaskHeartbeat), CheckResult::NotRun);
}

/// A storage that refuses to open fails the NVS check.
// uses-cert: stamp GOLD 9DDF-BC84-F78A-A2DD
TEST_F(SelfTestRunnerFixture, NvsOpenFailureFailsTheNvsCheck)
{
    runtime_.nvs.state.faults.open = boot_shell_test::kEspErrNvsFailed;
    runner_.runBootChecks();
    EXPECT_EQ(resultOf(CheckId::Nvs), CheckResult::Failed);
}

/// A failed counter write fails the guard check.
// uses-cert: stamp GOLD 19F1-C479-B122-310F
TEST_F(SelfTestRunnerFixture, FailedCounterWriteFailsTheGuardCheck)
{
    records_.history.failWrites();
    records_.history.setLastReset(boot::ResetKind::Panic);
    records_.guard.recordBoot();
    runner_.runBootChecks();
    EXPECT_EQ(resultOf(CheckId::GuardWrite), CheckResult::Failed);
}

/// Without a boot record, the guard check has no proof of a write yet.
// uses-cert: stamp GOLD FDB6-1825-6AD7-CF1E
TEST_F(SelfTestRunnerFixture, GuardWriteIsNotRunWithoutABootRecord)
{
    installSafeSlot();
    runner_.runBootChecks();
    EXPECT_EQ(resultOf(CheckId::GuardWrite), CheckResult::NotRun);
}

/// A boot after a normal reset still stores the unchanged counter, so the
/// guard check passes. Updated by the Architect's decision that every boot
/// writes the counter; the earlier version expected NotRun here.
// uses-cert: stamp GOLD 02D2-FB4E-E76B-EEA1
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
// uses-cert: stamp GOLD 81C7-87DE-2BE0-3B88
TEST_F(SelfTestRunnerFixture, MissingSafeSlotIsNotRunInsideTheWindow)
{
    runtime_.clock.setUptime(boot::kSafeSlotGrace - Delay{1});
    runner_.runBootChecks();
    EXPECT_EQ(resultOf(CheckId::SafeSlotPresent), CheckResult::NotRun);
}

/// Without a safe image once the window has passed, the check fails.
// uses-cert: stamp GOLD AE1D-43C4-6382-D4E9
TEST_F(SelfTestRunnerFixture, MissingSafeSlotFailsAfterTheWindow)
{
    runtime_.clock.setUptime(boot::kSafeSlotGrace);
    runner_.runBootChecks();
    EXPECT_EQ(resultOf(CheckId::SafeSlotPresent), CheckResult::Failed);
}

/// A safe image present passes the check whatever the uptime.
// uses-cert: stamp GOLD 5476-D212-CF23-3285
TEST_F(SelfTestRunnerFixture, SafeSlotPassesAfterTheWindowWhenPresent)
{
    installSafeSlot();
    runtime_.clock.setUptime(boot::kSafeSlotGrace + Delay{1});
    runner_.runBootChecks();
    EXPECT_EQ(resultOf(CheckId::SafeSlotPresent), CheckResult::Passed);
}

/// A NotRun check keeps a mature, healthy image from being confirmed: only
/// the other checks are passed here, the safe slot is still NotRun.
// uses-cert: stamp GOLD 5254-9919-F20E-CAD7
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
// uses-cert: stamp GOLD 827B-DBFD-5C3B-B93B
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
// uses-cert: stamp GOLD 536E-279A-E5F8-168A
TEST_F(SelfTestRunnerFixture, LinkDownIsNotRunNotFailed)
{
    startServer();
    runner_.runLiveChecks();
    EXPECT_EQ(resultOf(CheckId::Wifi), CheckResult::NotRun);
}

/// A server that does not listen yet leaves the loopback check NotRun.
// uses-cert: stamp GOLD C4B1-4913-FC79-C444
TEST_F(SelfTestRunnerFixture, ServerNotListeningIsNotRunNotFailed)
{
    runtime_.station.linkUp();
    runner_.runLiveChecks();
    EXPECT_EQ(resultOf(CheckId::HttpLoopback), CheckResult::NotRun);
}

/// A supervised task that has stopped fails the heartbeat check.
// uses-cert: stamp GOLD 103B-671B-F227-4951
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
// uses-cert: stamp GOLD 1F4D-7DA4-9877-17DA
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
// uses-cert: stamp GOLD 5D52-0825-A540-AF8A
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
// uses-cert: stamp GOLD DA99-97C6-507F-BD6F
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
// uses-cert: stamp GOLD F33B-A8C2-ECCD-F5A1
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
// uses-cert: stamp GOLD 591A-A762-035F-83B6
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
// uses-cert: stamp GOLD 1181-ACA3-9A56-B253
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
// uses-cert: stamp GOLD 6910-B633-6DF5-3EA9
TEST_F(SelfTestRunnerFixture, BootChecksWriteNothingToNvs)
{
    installSafeSlot();
    runner_.runBootChecks();
    expectNothingWritten();
}

/// A recheck only reads: at every uptime, with or without a safe image, no
/// NVS value is written and no flash partition is written or changed.
// uses-cert: stamp GOLD 566C-C96C-7C83-DE63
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
// uses-cert: stamp GOLD EDAF-DD4D-16DF-258B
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
// uses-cert: stamp GOLD 5BBD-7D28-FADA-E890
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

/// With the stack down the probe is never asked: lwIP would assert.
// uses-cert: stamp GOLD 99DF-D291-C5B7-9E86
TEST_F(SelfTestRunnerFixture, HttpCheckDoesNotProbeWithStackDown)
{
    startServer();
    runtime_.network.set(boot::NetworkStackStatus::Failed);
    runner_.recheck();
    EXPECT_EQ(rig_.http.state.loopbacks, 0U);
    EXPECT_EQ(resultOf(CheckId::HttpLoopback), CheckResult::NotRun);
}

/// A stack being retried is down too.
// uses-cert: stamp GOLD 8AA6-0307-F5EE-E07A
TEST_F(SelfTestRunnerFixture, HttpCheckDoesNotProbeWhileRetrying)
{
    startServer();
    runtime_.network.set(boot::NetworkStackStatus::Retrying);
    runner_.runLiveChecks();
    EXPECT_EQ(rig_.http.state.loopbacks, 0U);
    EXPECT_EQ(resultOf(CheckId::HttpLoopback), CheckResult::NotRun);
}

/// The station is not asked either.
// uses-cert: stamp GOLD 5C36-D454-3C80-35F8
TEST_F(SelfTestRunnerFixture, WifiCheckIsNotRunWithStackDown)
{
    runtime_.station.linkUp();
    runtime_.network.set(boot::NetworkStackStatus::Failed);
    runner_.runLiveChecks();
    EXPECT_EQ(resultOf(CheckId::Wifi), CheckResult::NotRun);
}

/// Once a retry succeeds the probe runs again and can pass.
// uses-cert: stamp GOLD 591F-1EC0-36E4-87A0
TEST_F(SelfTestRunnerFixture, HttpCheckProbesOnceTheStackIsBack)
{
    startServer();
    runtime_.network.set(boot::NetworkStackStatus::Retrying);
    runner_.runLiveChecks();
    runtime_.network.set(boot::NetworkStackStatus::Started);
    runner_.runLiveChecks();
    EXPECT_EQ(rig_.http.state.loopbacks, 1U);
    EXPECT_EQ(resultOf(CheckId::HttpLoopback), CheckResult::Passed);
}
