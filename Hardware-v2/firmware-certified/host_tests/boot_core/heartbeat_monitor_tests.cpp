// uses-cert: stamp-file GOLD 49CE-9AEC-8F3A-A9CD
/// @file
/// Host tests of the heartbeat monitor that watches the boot tasks.

#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/heartbeat_monitor.hpp"

namespace {

/// Instant at which the tasks of the tests are registered.
constexpr std::uint32_t kRegisteredAtMs = boot::kHeartbeatTimeoutMs;

/// Identity of the task at the given position of the supervision table.
// uses-cert: stamp GOLD DA63-7E74-069D-6CCD
boot::TaskId taskAt(std::size_t position)
{
    return static_cast<boot::TaskId>(position);
}

}  // namespace

/// Fixture with an empty monitor.
// uses-cert: stamp GOLD CFE0-1F88-9192-6342
class HeartbeatMonitorTest : public ::testing::Test {
protected:
    boot::HeartbeatMonitor monitor_;
};

// uses-cert: stamp GOLD 98AD-7A56-5014-95C7
TEST_F(HeartbeatMonitorTest, NoTaskSupervisedIsNeverStuck)
{
    EXPECT_FALSE(monitor_.anyStuck(boot::kHeartbeatTimeoutMs * 2));
}

// uses-cert: stamp GOLD 1A2F-14C1-4BCA-0549
TEST_F(HeartbeatMonitorTest, SilentTaskIsNotStuckAtTheTimeout)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), 0).has_value());
    EXPECT_FALSE(monitor_.anyStuck(boot::kHeartbeatTimeoutMs));
}

// uses-cert: stamp GOLD 3E99-9737-A8C6-6E15
TEST_F(HeartbeatMonitorTest, SilentTaskIsStuckOneMillisecondPastTheTimeout)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), 0).has_value());
    EXPECT_TRUE(monitor_.anyStuck(boot::kHeartbeatTimeoutMs + 1));
}

// uses-cert: stamp GOLD 9DBF-1F5D-4B22-FC5D
TEST_F(HeartbeatMonitorTest, NeverBeatenTaskCountsFromItsRegistration)
{
    ASSERT_TRUE(
        monitor_.registerTask(taskAt(0), kRegisteredAtMs).has_value());
    const std::uint32_t timeoutEnd =
        kRegisteredAtMs + boot::kHeartbeatTimeoutMs;
    EXPECT_FALSE(monitor_.anyStuck(timeoutEnd));
    EXPECT_TRUE(monitor_.anyStuck(timeoutEnd + 1));
}

// uses-cert: stamp GOLD A992-0D53-04E3-9809
TEST_F(HeartbeatMonitorTest, BeatRestartsTheTimeout)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), 0).has_value());
    ASSERT_TRUE(monitor_.anyStuck(boot::kHeartbeatTimeoutMs + 1));
    ASSERT_TRUE(monitor_.beat(taskAt(0), boot::kHeartbeatTimeoutMs + 1)
                    .has_value());
    EXPECT_FALSE(monitor_.anyStuck(boot::kHeartbeatTimeoutMs + 1));
}

// uses-cert: stamp GOLD 46A0-9A53-06F2-38AC
TEST_F(HeartbeatMonitorTest, OneSilentTaskIsStuckAmongBeatingOnes)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), 0).has_value());
    ASSERT_TRUE(monitor_.registerTask(taskAt(1), 0).has_value());
    ASSERT_TRUE(
        monitor_.beat(taskAt(0), boot::kHeartbeatTimeoutMs).has_value());
    EXPECT_TRUE(monitor_.anyStuck(boot::kHeartbeatTimeoutMs + 1));
}

// uses-cert: stamp GOLD A127-CC6F-466B-98CF
TEST_F(HeartbeatMonitorTest, StuckTaskRecoversWhenItBeatsAgain)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), 0).has_value());
    ASSERT_TRUE(monitor_.registerTask(taskAt(1), 0).has_value());
    ASSERT_TRUE(
        monitor_.beat(taskAt(0), boot::kHeartbeatTimeoutMs).has_value());
    ASSERT_TRUE(monitor_.beat(taskAt(1), boot::kHeartbeatTimeoutMs + 1)
                    .has_value());
    EXPECT_FALSE(monitor_.anyStuck(boot::kHeartbeatTimeoutMs + 1));
}

// uses-cert: stamp GOLD F5B8-C760-82B1-EEA8
TEST_F(HeartbeatMonitorTest, BeatOfUnknownTaskIsRefused)
{
    const auto beaten = monitor_.beat(taskAt(0), 0);
    ASSERT_FALSE(beaten.has_value());
    EXPECT_EQ(beaten.error(), boot::MonitorError::UnknownTask);
}

// uses-cert: stamp GOLD 384E-0992-5D22-B5C7
TEST_F(HeartbeatMonitorTest, SameTaskCannotBeRegisteredTwice)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), 0).has_value());
    const auto again = monitor_.registerTask(taskAt(0), 0);
    ASSERT_FALSE(again.has_value());
    EXPECT_EQ(again.error(), boot::MonitorError::AlreadyRegistered);
}

// uses-cert: stamp GOLD 8179-1303-89B3-4BD5
TEST_F(HeartbeatMonitorTest, RegistersUpToTheLimitThenRefuses)
{
    for (std::size_t position = 0; position < boot::kMaxSupervisedTasks;
         ++position) {
        ASSERT_TRUE(monitor_.registerTask(taskAt(position), 0).has_value());
    }
    const auto refused =
        monitor_.registerTask(taskAt(boot::kMaxSupervisedTasks), 0);
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.error(), boot::MonitorError::TableFull);
}
