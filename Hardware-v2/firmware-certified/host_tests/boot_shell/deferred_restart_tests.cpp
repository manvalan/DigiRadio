// uses-cert: stamp-file GOLD 2C4A-363C-149A-1449
/// @file
/// Tests of the deferred restart: the caller returns before the board
/// reboots, the reboot runs once in its own task, and a task that cannot
/// start does not lose the restart.

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot_shell/deferred_restart.hpp"
#include "boot_shell/idf_boot_control.hpp"
#include "boot_shell/task_constants.hpp"
#include "fake_esp_board.hpp"
#include "fake_esp_ota_api.hpp"
#include "fake_flash.hpp"
#include "fake_timing_apis.hpp"
#include "shell_fixture.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot_shell::RestartState;
using boot_shell_test::kSampleDelayMs;

/// Fixture: a deferred restart over the fake task and restart seams.
// uses-cert: stamp GOLD 8E62-AE00-D140-AFDC
class DeferredRestartTest : public boot_shell_test::OtaFixture {
public:
    /// Runs the task that was started, as the system would.
    // uses-cert: stamp GOLD 296E-0077-67AE-DBAE
    void runStartedTask()
    {
        const auto& spec = tasks_.started();
        ASSERT_TRUE(spec.has_value());
        spec->entry(spec->context);
    }

    /// Task seam that records the task started.
    boot_shell_test::FakeEspTaskApi tasks_;

    /// Blocking restart seam that records the delays asked for.
    boot_shell_test::FakeEspRestartApi chip_;

    /// Restart under test.
    boot_shell::DeferredRestart restart_{tasks_, chip_};
};

// uses-cert: stamp GOLD D562-17D5-D896-996A
TEST_F(DeferredRestartTest, NothingIsAskedBeforeARequest)
{
    EXPECT_EQ(restart_.state(), RestartState::Idle);
    EXPECT_FALSE(tasks_.started().has_value());
}

// uses-cert: stamp GOLD 27D2-0555-039E-41DF
TEST_F(DeferredRestartTest, RequestReturnsBeforeTheBoardRestarts)
{
    restart_.restartAfter(kSampleDelayMs);
    EXPECT_TRUE(chip_.delays().empty());
    EXPECT_EQ(restart_.state(), RestartState::Scheduled);
}

// uses-cert: stamp GOLD 6DC6-CA98-6DC4-3F81
TEST_F(DeferredRestartTest, TaskRestartsOnceAfterTheDelayAsked)
{
    restart_.restartAfter(kSampleDelayMs);
    runStartedTask();
    ASSERT_EQ(chip_.delays().size(), 1U);
    EXPECT_EQ(chip_.delays().front(), kSampleDelayMs);
    EXPECT_TRUE(tasks_.suspended());
}

// uses-cert: stamp GOLD A6FF-39E2-25B3-E4F9
TEST_F(DeferredRestartTest, TaskHasItsOwnNameStackAndPriority)
{
    restart_.restartAfter(kSampleDelayMs);
    ASSERT_TRUE(tasks_.started().has_value());
    EXPECT_STREQ(tasks_.started()->name, boot_shell::kRestartTaskName);
    EXPECT_EQ(tasks_.started()->stackWords,
              boot_shell::kRestartTaskStackBytes);
    EXPECT_EQ(tasks_.started()->priority, boot_shell::kRestartTaskPriority);
}

// uses-cert: stamp GOLD FCD7-6EC1-639F-7F47
TEST_F(DeferredRestartTest, SecondRequestStartsNoSecondTask)
{
    restart_.restartAfter(kSampleDelayMs);
    tasks_.failWith(boot_shell_test::kEspErrInvalidState);
    restart_.restartAfter(boot::kRestartDelayMs);
    EXPECT_TRUE(chip_.delays().empty());
    runStartedTask();
    ASSERT_EQ(chip_.delays().size(), 1U);
    EXPECT_EQ(chip_.delays().front(), kSampleDelayMs);
}

// uses-cert: stamp GOLD 7645-8FF2-5CA5-A135
TEST_F(DeferredRestartTest, TaskThatCannotStartRestartsAtOnce)
{
    tasks_.failWith(boot_shell_test::kEspErrInvalidState);
    restart_.restartAfter(kSampleDelayMs);
    ASSERT_EQ(chip_.delays().size(), 1U);
    EXPECT_EQ(chip_.delays().front(), 0U);
    EXPECT_EQ(restart_.state(), RestartState::Immediate);
}

// uses-cert: stamp GOLD 9E96-3216-9721-2475
TEST_F(DeferredRestartTest, RequestAfterAnImmediateRestartIsIgnored)
{
    tasks_.failWith(boot_shell_test::kEspErrInvalidState);
    restart_.restartAfter(kSampleDelayMs);
    restart_.restartAfter(kSampleDelayMs);
    EXPECT_EQ(chip_.delays().size(), 1U);
    EXPECT_EQ(restart_.state(), RestartState::Immediate);
}

// uses-cert: stamp GOLD 8C73-E342-0CF2-5911
TEST_F(DeferredRestartTest, BootControlReturnsBeforeTheBoardRestarts)
{
    boot_shell::IdfBootControl control{ota_, restart_};
    control.restart();
    EXPECT_TRUE(chip_.delays().empty());
    runStartedTask();
    ASSERT_EQ(chip_.delays().size(), 1U);
    EXPECT_EQ(chip_.delays().front(), boot::kRestartDelayMs);
}

// uses-cert: stamp GOLD F6BC-6500-50B6-9A34
TEST_F(DeferredRestartTest, BootControlReportsThePendingRestart)
{
    boot_shell::IdfBootControl control{ota_, restart_};
    EXPECT_EQ(control.restartState(), RestartState::Idle);
    control.restart();
    EXPECT_EQ(control.restartState(), RestartState::Scheduled);
}

}  // namespace
