// uses-cert: stamp-file GOLD 5D39-081E-6FDB-7773
/// @file
/// Host tests of the confirm task: it starts one task, beats, checks and asks
/// the application at each period, and never confirms before the window.

#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "../boot_core/fakes.hpp"
#include "../boot_core/fakes_io.hpp"
#include "boot/application.hpp"
#include "boot/boot_constants.hpp"
#include "boot/ota_endpoint.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/health_report.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "board_rigs.hpp"
#include "boot_shell/confirm_task.hpp"
#include "boot_shell/http_server.hpp"
#include "boot_shell/idf_ota_sink.hpp"
#include "boot_shell/self_test_runner.hpp"
#include "boot_shell/task_constants.hpp"
#include "diag/self_test_with_peripherals.hpp"
#include "diag_fakes.hpp"
#include "fake_boot_parts.hpp"
#include "fake_esp_http_api.hpp"
#include "fake_esp_nvs_api.hpp"
#include "fake_timing_apis.hpp"
#include "shell_fixture.hpp"
#include "shell_test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// A duration of the tests.
using Delay = core::Delay<core::ms>;

/// Periods that reach the confirm window: the last tick before it.
constexpr std::size_t kPeriodsBeforeWindow =
    core::convertTo<core::ms>(boot::kConfirmAnalogWindow).value() /
    boot::kConfirmPoll.value();

/// Periods that stay inside the grace time of the safe slot.
constexpr std::size_t kPeriodsInsideGrace =
    boot::kSafeSlotGrace.value() / boot::kConfirmPoll.value();

/// A supervised task that is not the confirm task, for the stuck case.
constexpr auto kOtherTask = boot::TaskId::Wifi;

/// Delay that moves the clock like the fake timeline, and lets the Wi-Fi
/// station join once the clock has reached the join time.
// uses-cert: stamp GOLD 0FF9-3443-C657-81BA
class JoiningDelay final : public boot::IDelay {
public:
    /// Binds the delay to the clock and the station, and sets the join time.
    // uses-cert: stamp GOLD 5ADB-12F4-2C99-4E0E
    JoiningDelay(boot_shell_test::FakeTimeline& clock,
                 boot_shell_test::FakeStation& station,
                 Delay joinAt) noexcept
        : clock_(clock), station_(station), joinAt_(joinAt)
    {
    }

    /// Advances the clock; the station joins when the join time is reached.
    // uses-cert: stamp GOLD E351-5C1D-AD89-805E
    void wait(Delay duration) override
    {
        clock_.wait(duration);
        if (clock_.now().fromOrigin() >= joinAt_) {
            station_.linkUp();
        }
    }

private:
    boot_shell_test::FakeTimeline& clock_;
    boot_shell_test::FakeStation& station_;
    Delay joinAt_;
};

/// Health of a board that is working, at the approved window.
// uses-cert: stamp GOLD A08C-2F39-9DB5-4738
boot::HealthReport healthyReport()
{
    boot::HealthReport report{};
    report.snapshot = boot::HealthSnapshot{at(Delay{0}), true, true, false,
                                           boot::HistoryHealth::Ok};
    report.reset = boot::ResetKind::PowerOn;
    report.slot.index =
        boot_shell_test::kRunningSlot;
    report.slot.content = boot::SlotContent::Production;
    report.slot.safeAvailable = true;
    report.confirmed = false;
    return report;
}

/// The self-test the application reads: the real runner with the peripheral
/// checks added, each of them passing unless a test changes it.
// uses-cert: stamp GOLD 4F1D-4FD8-5C17-27A4
struct GatedSelfTest {
    // uses-cert: stamp GOLD 84C0-D0DD-CB2E-B25B
    explicit GatedSelfTest(boot_shell::SelfTestInputs inputs) noexcept
        : runner(inputs)
    {
    }

    boot_shell::SelfTestRunner runner;
    diag_test::FilledRegistry peripherals;
    diag::SelfTestWithPeripherals gated{runner, peripherals.registry};
};

}  // namespace

/// Fixture: a real self-test runner and application over fakes, so that the
/// confirm task decides from the same checks the board would run.
// uses-cert: stamp GOLD 2783-A99E-419C-6E87
class ConfirmTaskFixture : public boot_shell_test::OtaFixture {
protected:
    /// Parts of the task over the fixture, with the given stop condition.
    // uses-cert: stamp GOLD 40C6-C232-C5C7-11A3
    boot_shell::ConfirmTaskParts partsWith(const boot::IRunCondition& run)
    {
        return boot_shell::ConfirmTaskParts{
            app_.application, runtime_.monitor, runtime_.clock,
            runtime_.clock, run};
    }

    /// Stop condition that runs the given number of periods from now.
    // uses-cert: stamp GOLD DE49-BCDE-E0E1-FBD4
    boot_shell_test::RunUntil untilPeriods(std::size_t periods) const
    {
        return boot_shell_test::RunUntil(
            runtime_.clock,
            boot::kConfirmPoll *
                static_cast<std::int64_t>(periods));
    }

    /// Starts the task and expects success.
    // uses-cert: stamp GOLD 0A3F-D604-5177-621D
    void startTask(boot_shell::ConfirmTask& task)
    {
        ASSERT_TRUE(task.start().has_value());
    }

    /// Board whose every check passes, with the link up and the server on.
    /// The start order records the boot before any check, so the board does
    /// the same: without that record the guard check has no proof and waits.
    // uses-cert: stamp GOLD FA7A-E1C1-EF3B-14D1
    void arrangeHealthyBoard()
    {
        installSlot(boot_shell_test::kOtherSlotIndex,
                    boot_shell_test::imageWithMarkerAt(
                        boot_shell_test::kMarkerMidOffset));
        arrangeBoardWithoutSafeSlot();
    }

    /// Board as the start leaves it when no safe image is on the other slot:
    /// the link is up, the server answers, the boot is recorded and checked.
    // uses-cert: stamp GOLD FEE5-3C22-1D3C-86CA
    void arrangeBoardWithoutSafeSlot()
    {
        runtime_.station.linkUp();
        ASSERT_TRUE(rig_.server.start().has_value());
        records_.guard.recordBoot();
        selfTest_.runner.runBootChecks();
        app_.health.setReport(healthyReport());
    }

    /// Number of confirmations the control received.
    // uses-cert: stamp GOLD 34D2-5315-BA0F-A5B5
    std::size_t confirmationCount() const
    {
        return static_cast<std::size_t>(rig_.control.confirms);
    }

    /// Number of rejections the control received.
    // uses-cert: stamp GOLD 5B7F-2A3E-0BBF-B194
    std::size_t rejectionCount() const
    {
        return static_cast<std::size_t>(rig_.control.rejects);
    }

    boot_shell_test::ServerRig rig_{ota_, table_};
    boot_shell_test::RecordRig records_;
    boot_shell_test::RuntimeRig runtime_;
    boot_shell::HealthProbe probe_{rig_.http};
    GatedSelfTest selfTest_{boot_shell::SelfTestInputs{
        runtime_.nvs, runtime_.station,
        {probe_, boot::NetworkUpGate{runtime_.network}}, runtime_.monitor,
        runtime_.clock, records_.guard, {table_, records_.install}}};
    boot_shell_test::AppRig app_{
        boot_shell_test::AppWiring{records_, rig_, table_,
                                   selfTest_.gated}};
    boot_shell_test::FakeEspTaskApi tasks_;
};

/// Starting the task creates one task with the confirm name, the approved
/// stack and the approved priority.
// uses-cert: stamp GOLD 15DC-D847-C153-8EDA
TEST_F(ConfirmTaskFixture, StartCreatesTheConfirmTask)
{
    const auto run = untilPeriods(0);
    boot_shell::ConfirmTask task(tasks_, partsWith(run));
    startTask(task);
    ASSERT_TRUE(tasks_.started().has_value());
    EXPECT_STREQ(tasks_.started()->name, boot_shell::kConfirmTaskName);
    EXPECT_EQ(tasks_.started()->stackWords,
              boot_shell::kConfirmTaskStackBytes);
    EXPECT_EQ(tasks_.started()->priority, boot_shell::kConfirmTaskPriority);
}

/// The size is not lowered without a measure on the board.
// uses-cert: stamp GOLD F664-9A93-B4FC-3E48
TEST_F(ConfirmTaskFixture, TheStackStaysUntilItIsMeasured)
{
    EXPECT_EQ(boot_shell::kConfirmTaskStackBytes,
              boot_shell_test::kExpectedConfirmStackBytes);
}

/// A task the system refuses to create is reported, not hidden.
// uses-cert: stamp GOLD 4199-3205-B5F1-3982
TEST_F(ConfirmTaskFixture, RefusedTaskCreationIsReported)
{
    tasks_.failWith(boot_shell::kEspFail);
    const auto run = untilPeriods(0);
    boot_shell::ConfirmTask task(tasks_, partsWith(run));
    const auto started = task.start();
    ASSERT_FALSE(started.has_value());
    EXPECT_EQ(started.error(), boot::BootError::TaskStartFailed);
}

/// Just before the minimum window nothing is confirmed.
// uses-cert: stamp GOLD AB97-CCD9-E36D-8D92
TEST_F(ConfirmTaskFixture, NothingIsConfirmedBeforeTheMinimumWindow)
{
    arrangeHealthyBoard();
    const auto run = untilPeriods(kPeriodsBeforeWindow);
    boot_shell::ConfirmTask task(tasks_, partsWith(run));
    startTask(task);
    task.runPeriods();
    EXPECT_EQ(confirmationCount(), 0U);
    EXPECT_EQ(rejectionCount(), 0U);
}

/// At the minimum window, with every check passed, the image is confirmed.
// uses-cert: stamp GOLD 8227-6B81-9E5E-A3F6
TEST_F(ConfirmTaskFixture, TheImageIsConfirmedAtTheMinimumWindow)
{
    arrangeHealthyBoard();
    const auto run = untilPeriods(kPeriodsBeforeWindow + 1);
    boot_shell::ConfirmTask task(tasks_, partsWith(run));
    startTask(task);
    task.runPeriods();
    EXPECT_EQ(confirmationCount(), 1U);
}

/// A check that has not passed yet keeps the image waiting, however long the
/// board runs.
// uses-cert: stamp GOLD 210C-D3D8-310E-652E
TEST_F(ConfirmTaskFixture, ANotRunCheckBlocksTheConfirmation)
{
    arrangeHealthyBoard();
    runtime_.station.linkDown();
    const auto run = untilPeriods(kPeriodsBeforeWindow * 2);
    boot_shell::ConfirmTask task(tasks_, partsWith(run));
    startTask(task);
    task.runPeriods();
    EXPECT_EQ(confirmationCount(), 0U);
    EXPECT_EQ(rejectionCount(), 0U);
}

/// A peripheral that has not passed keeps an otherwise healthy image waiting.
// uses-cert: stamp GOLD E122-2AE2-008F-9393
TEST_F(ConfirmTaskFixture, APendingPeripheralBlocksTheConfirmation)
{
    arrangeHealthyBoard();
    selfTest_.peripherals.checks.front().outcome = diag::Outcome::NotRun;
    const auto run = untilPeriods(kPeriodsBeforeWindow * 2);
    boot_shell::ConfirmTask task(tasks_, partsWith(run));
    startTask(task);
    task.runPeriods();
    EXPECT_EQ(confirmationCount(), 0U);
    EXPECT_EQ(rejectionCount(), 0U);
}

/// A check that has found a fault rejects the image at once.
// uses-cert: stamp GOLD 5B3D-5D65-3D21-CF3A
TEST_F(ConfirmTaskFixture, AFailedCheckRejectsTheImageAtOnce)
{
    arrangeHealthyBoard();
    ASSERT_TRUE(runtime_.monitor.registerTask(kOtherTask, at(Delay{0}))
                    .has_value());
    runtime_.clock.setUptime(boot::kHeartbeatTimeout + Delay{1});
    const boot_shell_test::RunUntil run(
        runtime_.clock, boot::kHeartbeatTimeout + boot::kConfirmPoll +
                             Delay{1});
    boot_shell::ConfirmTask task(tasks_, partsWith(run));
    task.runPeriods();
    EXPECT_EQ(rejectionCount(), 1U);
    EXPECT_EQ(confirmationCount(), 0U);
}

/// Once the image is confirmed, later periods do nothing more.
// uses-cert: stamp GOLD E73B-FC5A-C64B-9DA8
TEST_F(ConfirmTaskFixture, AConfirmedImageIsConfirmedOnlyOnce)
{
    arrangeHealthyBoard();
    const auto run = untilPeriods(kPeriodsBeforeWindow + 1
                                  + boot_shell_test::kExtraPeriods);
    boot_shell::ConfirmTask task(tasks_, partsWith(run));
    startTask(task);
    task.runPeriods();
    EXPECT_EQ(confirmationCount(), 1U);
}

/// Each period beats the heartbeat of the confirm task, so a task that runs
/// past the timeout is not seen as stuck.
// uses-cert: stamp GOLD 0AD5-8B46-4260-5872
TEST_F(ConfirmTaskFixture, EachPeriodBeatsTheHeartbeat)
{
    arrangeHealthyBoard();
    const boot_shell_test::RunUntil run(
        runtime_.clock, boot::kHeartbeatTimeout + boot::kConfirmPoll +
                             Delay{1});
    boot_shell::ConfirmTask task(tasks_, partsWith(run));
    startTask(task);
    runtime_.clock.setUptime(boot::kHeartbeatTimeout + Delay{1});
    task.runPeriods();
    EXPECT_FALSE(runtime_.monitor.anyStuck(runtime_.clock.now()));
}

/// When the loop ends, the task parks itself so its stack stays alive.
// uses-cert: stamp GOLD 0A82-DA8A-4F9E-4E14
TEST_F(ConfirmTaskFixture, WhenTheLoopEndsTheTaskParksItself)
{
    const auto run = untilPeriods(0);
    boot_shell::ConfirmTask task(tasks_, partsWith(run));
    startTask(task);
    const boot_shell::TaskSpec& spec = *tasks_.started();
    spec.entry(spec.context);
    EXPECT_TRUE(tasks_.suspended());
}

/// Without a safe image the safe-slot check waits inside the window, so the
/// image is neither rejected nor confirmed there.
// uses-cert: stamp GOLD 04F3-D2CC-1CE2-EACC
TEST_F(ConfirmTaskFixture, AMissingSafeImageWaitsInsideTheWindow)
{
    arrangeBoardWithoutSafeSlot();
    const auto run = untilPeriods(kPeriodsInsideGrace);
    boot_shell::ConfirmTask task(tasks_, partsWith(run));
    startTask(task);
    task.runPeriods();
    EXPECT_EQ(rejectionCount(), 0U);
    EXPECT_EQ(confirmationCount(), 0U);
}

/// Without a safe image, the recheck at the window finds the check Failed:
/// the image is rejected through the control and never confirmed.
// uses-cert: stamp GOLD EAA3-3310-1C70-7B67
TEST_F(ConfirmTaskFixture, AMissingSafeImageIsRejectedAtTheWindow)
{
    arrangeBoardWithoutSafeSlot();
    const auto run = untilPeriods(kPeriodsBeforeWindow + 1);
    boot_shell::ConfirmTask task(tasks_, partsWith(run));
    startTask(task);
    task.runPeriods();
    EXPECT_EQ(rejectionCount(), 1U);
    EXPECT_EQ(confirmationCount(), 0U);
}

/// A Wi-Fi link that joins after the start turns its NotRun into Passed on a
/// later period, so the mature image is confirmed at the window.
// uses-cert: stamp GOLD 9FFF-FFF7-3863-FECB
TEST_F(ConfirmTaskFixture, AWifiLinkThatJoinsLaterIsConfirmedAtTheWindow)
{
    arrangeHealthyBoard();
    runtime_.station.linkDown();
    JoiningDelay joining{runtime_.clock, runtime_.station,
                         Delay{
                             boot::kSafeSlotGrace.value() / 2}};
    const auto run = untilPeriods(kPeriodsBeforeWindow + 1);
    boot_shell::ConfirmTaskParts parts{
        app_.application, runtime_.monitor, runtime_.clock, joining, run};
    boot_shell::ConfirmTask task(tasks_, parts);
    startTask(task);
    task.runPeriods();
    EXPECT_EQ(confirmationCount(), 1U);
    EXPECT_EQ(rejectionCount(), 0U);
}
