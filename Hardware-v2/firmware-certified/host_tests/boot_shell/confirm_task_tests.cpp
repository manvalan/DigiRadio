// uses-cert: stamp-file GOLD 9193-41F9-29DD-9036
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
// uses-cert: stamp GOLD EFAE-47AC-9BFE-7B79
class JoiningDelay final : public boot::IDelay {
public:
    /// Binds the delay to the clock and the station, and sets the join time.
    // uses-cert: stamp GOLD 60BC-387B-7D4B-75FA
    JoiningDelay(boot_shell_test::FakeTimeline& clock,
                 boot_shell_test::FakeStation& station,
                 Delay joinAt) noexcept
        : clock_(clock), station_(station), joinAt_(joinAt)
    {
    }

    /// Advances the clock; the station joins when the join time is reached.
    // uses-cert: stamp GOLD BCF3-881C-E712-A2BD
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
// uses-cert: stamp GOLD 8521-1E4D-C5AE-3E63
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
// uses-cert: stamp GOLD 73B9-5569-C888-E389
struct GatedSelfTest {
    // uses-cert: stamp GOLD C4C3-7748-C678-1483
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
// uses-cert: stamp GOLD D474-11A8-5812-8B3A
class ConfirmTaskFixture : public boot_shell_test::OtaFixture {
protected:
    /// Parts of the task over the fixture, with the given stop condition.
    // uses-cert: stamp GOLD 7289-4132-ACD5-526A
    boot_shell::ConfirmTaskParts partsWith(const boot::IRunCondition& run)
    {
        return boot_shell::ConfirmTaskParts{
            app_.application, runtime_.monitor, runtime_.clock,
            runtime_.clock, run};
    }

    /// Stop condition that runs the given number of periods from now.
    // uses-cert: stamp GOLD 1F9C-38C6-9355-75EE
    boot_shell_test::RunUntil untilPeriods(std::size_t periods) const
    {
        return boot_shell_test::RunUntil(
            runtime_.clock,
            boot::kConfirmPoll *
                static_cast<std::int64_t>(periods));
    }

    /// Starts the task and expects success.
    // uses-cert: stamp GOLD AA66-EBA0-31CB-3159
    void startTask(boot_shell::ConfirmTask& task)
    {
        ASSERT_TRUE(task.start().has_value());
    }

    /// Board whose every check passes, with the link up and the server on.
    /// The start order records the boot before any check, so the board does
    /// the same: without that record the guard check has no proof and waits.
    // uses-cert: stamp GOLD FC3F-5500-6BE4-7FF7
    void arrangeHealthyBoard()
    {
        installSlot(boot_shell_test::kOtherSlotIndex,
                    boot_shell_test::imageWithMarkerAt(
                        boot_shell_test::kMarkerMidOffset));
        arrangeBoardWithoutSafeSlot();
    }

    /// Board as the start leaves it when no safe image is on the other slot:
    /// the link is up, the server answers, the boot is recorded and checked.
    // uses-cert: stamp GOLD 3625-C3EE-CEA7-866B
    void arrangeBoardWithoutSafeSlot()
    {
        runtime_.station.linkUp();
        ASSERT_TRUE(rig_.server.start().has_value());
        records_.guard.recordBoot();
        selfTest_.runner.runBootChecks();
        app_.health.setReport(healthyReport());
    }

    /// Number of confirmations the control received.
    // uses-cert: stamp GOLD 1A91-D28F-0CF5-DAFA
    std::size_t confirmationCount() const
    {
        return static_cast<std::size_t>(rig_.control.confirms);
    }

    /// Number of rejections the control received.
    // uses-cert: stamp GOLD 804D-6892-C613-1AA4
    std::size_t rejectionCount() const
    {
        return static_cast<std::size_t>(rig_.control.rejects);
    }

    boot_shell_test::ServerRig rig_{ota_, table_};
    boot_shell_test::RecordRig records_;
    boot_shell_test::RuntimeRig runtime_;
    boot_shell::HealthProbe probe_{rig_.http};
    GatedSelfTest selfTest_{boot_shell::SelfTestInputs{
        runtime_.nvs, runtime_.station, probe_, runtime_.monitor,
        runtime_.clock, records_.guard, table_}};
    boot_shell_test::AppRig app_{
        boot_shell_test::AppWiring{records_, rig_, table_,
                                   selfTest_.gated}};
    boot_shell_test::FakeEspTaskApi tasks_;
};

/// Starting the task creates one task with the confirm name, the approved
/// stack and the approved priority.
// uses-cert: stamp GOLD 5226-2920-CFF0-9E8F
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
// uses-cert: stamp GOLD EC97-691C-B4B5-1E2D
TEST_F(ConfirmTaskFixture, TheStackStaysUntilItIsMeasured)
{
    EXPECT_EQ(boot_shell::kConfirmTaskStackBytes,
              boot_shell_test::kExpectedConfirmStackBytes);
}

/// A task the system refuses to create is reported, not hidden.
// uses-cert: stamp GOLD DEC3-E414-A87C-1596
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
// uses-cert: stamp GOLD 1923-AE09-607A-BBBB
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
// uses-cert: stamp GOLD D952-ACBA-3213-643A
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
// uses-cert: stamp GOLD 2198-E339-B25B-20B8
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
// uses-cert: stamp GOLD 81A0-32C7-1E48-6FDE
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
// uses-cert: stamp GOLD 7460-BDF2-06E8-1A5D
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
// uses-cert: stamp GOLD 399D-81D9-34A2-3F3F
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
// uses-cert: stamp GOLD E490-54D0-3B5C-005C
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
// uses-cert: stamp GOLD 0421-F2C9-3EA2-1CAB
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
// uses-cert: stamp GOLD 9E81-4465-A8DD-261B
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
// uses-cert: stamp GOLD 61ED-593F-94BC-B1F4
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
// uses-cert: stamp GOLD BA7D-46E4-81F6-5161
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
