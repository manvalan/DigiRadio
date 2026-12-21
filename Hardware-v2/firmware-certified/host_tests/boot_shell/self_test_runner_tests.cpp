// uses-cert: stamp-file GOLD A05B-53FA-E47E-6DF6
/// @file
/// Host tests of the self-test runner: each of the six checks records the
/// outcome the board really shows, and a check that did not run stays NotRun.

#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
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

namespace {

using boot::CheckId;
using boot::CheckResult;
using boot_shell_test::FakeEspHttpApi;
using boot_shell_test::FakeEspNvsApi;
using boot_shell_test::FakeHttpExchange;

}  // namespace

/// Fixture: the runner over fake sources, with a real HTTP server, probe,
/// monitor and slot table, so that every check reads a real condition.
// uses-cert: stamp GOLD D3F4-F5D8-1F40-70F2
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

    /// Installs a safe image on the other slot, as the safe build leaves it.
    // uses-cert: stamp GOLD 1E39-FF24-36AE-96FA
    void installSafeSlot()
    {
        installSlot(boot_shell_test::kOtherSlotIndex,
                    boot_shell_test::imageWithMarkerAt(
                        boot_shell_test::kMarkerMidOffset));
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
// uses-cert: stamp GOLD E17C-30CE-953A-64C0
TEST_F(SelfTestRunnerFixture, HealthyBoardPassesTheBootChecks)
{
    installSafeSlot();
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

/// Without a safe image on the other slot, the safe-slot check fails.
// uses-cert: stamp GOLD 0C10-3B77-E99B-B722
TEST_F(SelfTestRunnerFixture, MissingSafeSlotFailsItsCheck)
{
    runner_.runBootChecks();
    EXPECT_EQ(resultOf(CheckId::SafeSlotPresent), CheckResult::Failed);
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
// uses-cert: stamp GOLD 82AE-8164-01A9-FBAD
TEST_F(SelfTestRunnerFixture, StuckTaskFailsTheHeartbeatCheck)
{
    ASSERT_TRUE(runtime_.monitor.registerTask(boot_shell::kConfirmTaskId, 0)
                    .has_value());
    runtime_.clock.setNowMs(boot::kHeartbeatTimeoutMs + 1);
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
