// uses-cert: stamp-file GOLD 72F8-2CDA-3D38-6F0A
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
using boot_shell_test::kSampleDelay;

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

// uses-cert: stamp GOLD 3687-9282-6B4D-3EB5
TEST_F(DeferredRestartTest, RequestReturnsBeforeTheBoardRestarts)
{
    restart_.restartAfter(kSampleDelay);
    EXPECT_TRUE(chip_.delays().empty());
    EXPECT_EQ(restart_.state(), RestartState::Scheduled);
}

// uses-cert: stamp GOLD 4A44-58B9-003F-BCED
TEST_F(DeferredRestartTest, TaskRestartsOnceAfterTheDelayAsked)
{
    restart_.restartAfter(kSampleDelay);
    runStartedTask();
    ASSERT_EQ(chip_.delays().size(), 1U);
    EXPECT_EQ(chip_.delays().front(), kSampleDelay);
    EXPECT_TRUE(tasks_.suspended());
}

// uses-cert: stamp GOLD 6396-436A-B0DA-A235
TEST_F(DeferredRestartTest, TaskHasItsOwnNameStackAndPriority)
{
    restart_.restartAfter(kSampleDelay);
    ASSERT_TRUE(tasks_.started().has_value());
    EXPECT_STREQ(tasks_.started()->name, boot_shell::kRestartTaskName);
    EXPECT_EQ(tasks_.started()->stackWords,
              boot_shell::kRestartTaskStackBytes);
    EXPECT_EQ(tasks_.started()->priority, boot_shell::kRestartTaskPriority);
}

// uses-cert: stamp GOLD 105C-036C-8D52-54D1
TEST_F(DeferredRestartTest, SecondRequestStartsNoSecondTask)
{
    restart_.restartAfter(kSampleDelay);
    tasks_.failWith(boot_shell_test::kEspErrInvalidState);
    restart_.restartAfter(boot::kRestartDelay);
    EXPECT_TRUE(chip_.delays().empty());
    runStartedTask();
    ASSERT_EQ(chip_.delays().size(), 1U);
    EXPECT_EQ(chip_.delays().front(), kSampleDelay);
}

// uses-cert: stamp GOLD 2CD6-4430-BA3A-4817
TEST_F(DeferredRestartTest, TaskThatCannotStartRestartsAtOnce)
{
    tasks_.failWith(boot_shell_test::kEspErrInvalidState);
    restart_.restartAfter(kSampleDelay);
    ASSERT_EQ(chip_.delays().size(), 1U);
    EXPECT_EQ(chip_.delays().front(), core::Delay<core::ms>{0});
    EXPECT_EQ(restart_.state(), RestartState::Immediate);
}

// uses-cert: stamp GOLD 869B-9894-1348-5F53
TEST_F(DeferredRestartTest, RequestAfterAnImmediateRestartIsIgnored)
{
    tasks_.failWith(boot_shell_test::kEspErrInvalidState);
    restart_.restartAfter(kSampleDelay);
    restart_.restartAfter(kSampleDelay);
    EXPECT_EQ(chip_.delays().size(), 1U);
    EXPECT_EQ(restart_.state(), RestartState::Immediate);
}

// uses-cert: stamp GOLD 061F-8D7C-4C61-B140
TEST_F(DeferredRestartTest, BootControlReturnsBeforeTheBoardRestarts)
{
    boot_shell::IdfBootControl control{ota_, restart_};
    control.restart();
    EXPECT_TRUE(chip_.delays().empty());
    runStartedTask();
    ASSERT_EQ(chip_.delays().size(), 1U);
    EXPECT_EQ(chip_.delays().front(), boot::kRestartDelay);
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
