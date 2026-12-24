// uses-cert: stamp-file GOLD 14F3-3E46-4FBD-B840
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
// uses-cert: stamp GOLD 238C-21FB-E714-4BCC
class DeferredRestartTest : public boot_shell_test::OtaFixture {
public:
    /// Runs the task that was started, as the system would.
    // uses-cert: stamp GOLD E9B2-AE70-A8A5-456E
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

// uses-cert: stamp GOLD 1785-0F08-95AD-5722
TEST_F(DeferredRestartTest, NothingIsAskedBeforeARequest)
{
    EXPECT_EQ(restart_.state(), RestartState::Idle);
    EXPECT_FALSE(tasks_.started().has_value());
}

// uses-cert: stamp GOLD 7DEB-C21E-5323-121A
TEST_F(DeferredRestartTest, RequestReturnsBeforeTheBoardRestarts)
{
    restart_.restartAfter(kSampleDelay);
    EXPECT_TRUE(chip_.delays().empty());
    EXPECT_EQ(restart_.state(), RestartState::Scheduled);
}

// uses-cert: stamp GOLD 3951-CD4A-E6F0-AB26
TEST_F(DeferredRestartTest, TaskRestartsOnceAfterTheDelayAsked)
{
    restart_.restartAfter(kSampleDelay);
    runStartedTask();
    ASSERT_EQ(chip_.delays().size(), 1U);
    EXPECT_EQ(chip_.delays().front(), kSampleDelay);
    EXPECT_TRUE(tasks_.suspended());
}

// uses-cert: stamp GOLD 4028-1115-340E-6C43
TEST_F(DeferredRestartTest, TaskHasItsOwnNameStackAndPriority)
{
    restart_.restartAfter(kSampleDelay);
    ASSERT_TRUE(tasks_.started().has_value());
    EXPECT_STREQ(tasks_.started()->name, boot_shell::kRestartTaskName);
    EXPECT_EQ(tasks_.started()->stackWords,
              boot_shell::kRestartTaskStackBytes);
    EXPECT_EQ(tasks_.started()->priority, boot_shell::kRestartTaskPriority);
}

// uses-cert: stamp GOLD 9C4B-B409-31EC-748D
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

// uses-cert: stamp GOLD 9E06-51E4-BCF7-AB5F
TEST_F(DeferredRestartTest, TaskThatCannotStartRestartsAtOnce)
{
    tasks_.failWith(boot_shell_test::kEspErrInvalidState);
    restart_.restartAfter(kSampleDelay);
    ASSERT_EQ(chip_.delays().size(), 1U);
    EXPECT_EQ(chip_.delays().front(), core::Delay<core::ms>{0});
    EXPECT_EQ(restart_.state(), RestartState::Immediate);
}

// uses-cert: stamp GOLD 9D8C-C044-14E6-3462
TEST_F(DeferredRestartTest, RequestAfterAnImmediateRestartIsIgnored)
{
    tasks_.failWith(boot_shell_test::kEspErrInvalidState);
    restart_.restartAfter(kSampleDelay);
    restart_.restartAfter(kSampleDelay);
    EXPECT_EQ(chip_.delays().size(), 1U);
    EXPECT_EQ(restart_.state(), RestartState::Immediate);
}

// uses-cert: stamp GOLD 6BFA-E185-5E06-8487
TEST_F(DeferredRestartTest, BootControlReturnsBeforeTheBoardRestarts)
{
    boot_shell::IdfBootControl control{ota_, restart_};
    control.restart();
    EXPECT_TRUE(chip_.delays().empty());
    runStartedTask();
    ASSERT_EQ(chip_.delays().size(), 1U);
    EXPECT_EQ(chip_.delays().front(), boot::kRestartDelay);
}

// uses-cert: stamp GOLD EFBA-4AB6-957C-9296
TEST_F(DeferredRestartTest, BootControlReportsThePendingRestart)
{
    boot_shell::IdfBootControl control{ota_, restart_};
    EXPECT_EQ(control.restartState(), RestartState::Idle);
    control.restart();
    EXPECT_EQ(control.restartState(), RestartState::Scheduled);
}

}  // namespace
