// uses-cert: stamp-file GOLD D83C-9529-2262-77E9
/// @file
/// Host tests of the heartbeat monitor that watches the boot tasks.

#include <cstddef>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <thread>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "test_constants.hpp"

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

/// The table holds ten tasks: an eleventh one is refused.
// uses-cert: stamp GOLD DD63-7695-BFCC-A2E9
TEST_F(HeartbeatMonitorTest, TenTasksRegisterAndTheEleventhIsRefused)
{
    for (std::size_t position = 0;
         position < boot_test::kExpectedSupervisedTasks; ++position) {
        ASSERT_TRUE(monitor_.registerTask(taskAt(position), 0).has_value());
    }
    const auto refused = monitor_.registerTask(
        taskAt(boot_test::kExpectedSupervisedTasks), 0);
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.error(), boot::MonitorError::TableFull);
}

/// Every named place is inside the table, and all of them register together.
// uses-cert: stamp GOLD 4632-FB2B-2A68-5899
TEST_F(HeartbeatMonitorTest, EveryNamedTaskHasAPlaceInTheTable)
{
    using boot::TaskId;
    constexpr auto kTasks = std::to_array<TaskId>(
        {TaskId::Confirm, TaskId::Wifi, TaskId::Ble,
         TaskId::Radio, TaskId::Dsp, TaskId::Bt,
         TaskId::Output, TaskId::Services});
    static_assert(kTasks.size() == boot_test::kExpectedTaskPlaces.size());
    for (const TaskId task : kTasks) {
        EXPECT_LT(static_cast<std::size_t>(task), boot::kMaxSupervisedTasks);
        EXPECT_TRUE(monitor_.registerTask(task, 0).has_value());
    }
}

/// Each name keeps the place decided for it.
// uses-cert: stamp GOLD 1244-38FD-6243-9155
TEST_F(HeartbeatMonitorTest, NamedTasksHaveTheDecidedPlaces)
{
    using boot::TaskId;
    constexpr auto kTasks = std::to_array<TaskId>(
        {TaskId::Confirm, TaskId::Wifi, TaskId::Ble, TaskId::Radio,
         TaskId::Dsp, TaskId::Bt, TaskId::Output, TaskId::Services});
    for (std::size_t index = 0; index < kTasks.size(); ++index) {
        EXPECT_EQ(static_cast<std::size_t>(kTasks[index]),
                  boot_test::kExpectedTaskPlaces.at(index));
    }
}

/// Publishes one beat per round: the beat is recorded first, then the round
/// number is published to the watching thread.
// uses-cert: stamp GOLD 1A2C-86B1-D607-A4D7
void beatRounds(boot::HeartbeatMonitor& monitor,
                std::atomic<std::uint32_t>& published)
{
    for (std::uint32_t nowMs = 1; nowMs <= boot_test::kConcurrentRounds;
         ++nowMs) {
        EXPECT_TRUE(monitor.beat(taskAt(0), nowMs).has_value());
        published.store(nowMs, std::memory_order_release);
    }
}

/// Queries the stuck state at each published round, and notes any answer
/// that reports a stuck task.
// uses-cert: stamp GOLD 25C9-0732-D34C-47C7
void watchPublished(const boot::HeartbeatMonitor& monitor,
                    const std::atomic<std::uint32_t>& published,
                    std::atomic<bool>& stuckSeen)
{
    for (std::uint32_t round = 0; round < boot_test::kConcurrentRounds;
         ++round) {
        const std::uint32_t nowMs =
            published.load(std::memory_order_acquire);
        if (monitor.anyStuck(nowMs)) {
            stuckSeen.store(true);
        }
    }
}

/// The monitor is shared by the task that beats and the task that watches:
/// every stuck query made while beats are published sees a coherent table,
/// and a task that beats at each published time is never reported stuck.
// uses-cert: stamp GOLD C60F-40DE-0A69-B24A
TEST_F(HeartbeatMonitorTest, BeatsAndStuckQueriesAgreeAcrossThreads)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), 0).has_value());
    std::atomic<std::uint32_t> published{0};
    std::atomic<bool> stuckSeen{false};
    std::thread beater([this, &published] {
        beatRounds(monitor_, published);
    });
    std::thread watcher([this, &published, &stuckSeen] {
        watchPublished(monitor_, published, stuckSeen);
    });
    beater.join();
    watcher.join();
    EXPECT_FALSE(stuckSeen.load());
}

/// Tasks registered on one thread while another thread queries the stuck
/// state: every query sees the tasks registered so far, all beating at zero,
/// so no query reports a stuck task.
// uses-cert: stamp GOLD F73B-3606-2644-9E52
TEST_F(HeartbeatMonitorTest, RegistrationAndStuckQueriesAgreeAcrossThreads)
{
    std::thread registrar([this] {
        for (std::size_t position = 0; position < boot::kMaxSupervisedTasks;
             ++position) {
            EXPECT_TRUE(monitor_.registerTask(taskAt(position), 0).has_value());
        }
    });
    std::thread watcher([this] {
        for (std::uint32_t round = 0; round < boot_test::kConcurrentRounds;
             ++round) {
            EXPECT_FALSE(monitor_.anyStuck(0));
        }
    });
    registrar.join();
    watcher.join();
}
