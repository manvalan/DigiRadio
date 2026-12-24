// uses-cert: stamp-file GOLD 197D-46E7-9704-9231
/// @file
/// Host tests of the heartbeat monitor that watches the boot tasks.

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <thread>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// A duration of the monitor.
using Delay = core::Delay<core::ms>;

/// Instant at which the tasks of the tests are registered.
constexpr core::Delay<core::ms> kRegisteredAt = boot::kHeartbeatTimeout;

/// Identity of the task at the given position of the supervision table.
// uses-cert: stamp GOLD 753F-6893-35E1-4002
boot::TaskId taskAt(std::size_t position)
{
    return static_cast<boot::TaskId>(position);
}

}  // namespace

/// Fixture with an empty monitor.
// uses-cert: stamp GOLD B25E-6031-E91C-75CE
class HeartbeatMonitorTest : public ::testing::Test {
protected:
    boot::HeartbeatMonitor monitor_;
};

// uses-cert: stamp GOLD A6D2-9375-5FF0-F3BA
TEST_F(HeartbeatMonitorTest, NoTaskSupervisedIsNeverStuck)
{
    EXPECT_FALSE(monitor_.anyStuck(at(boot::kHeartbeatTimeout * 2)));
}

// uses-cert: stamp GOLD ECB5-A69C-F5EC-5BCF
TEST_F(HeartbeatMonitorTest, SilentTaskIsNotStuckAtTheTimeout)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), at(Delay{0})).has_value());
    EXPECT_FALSE(monitor_.anyStuck(at(boot::kHeartbeatTimeout)));
}

// uses-cert: stamp GOLD AE5D-5304-A4BA-43C7
TEST_F(HeartbeatMonitorTest, SilentTaskIsStuckOneMillisecondPastTheTimeout)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), at(Delay{0})).has_value());
    EXPECT_TRUE(monitor_.anyStuck(at(boot::kHeartbeatTimeout + Delay{1})));
}

// uses-cert: stamp GOLD 5B09-1419-07FB-8021
TEST_F(HeartbeatMonitorTest, NeverBeatenTaskCountsFromItsRegistration)
{
    ASSERT_TRUE(
        monitor_.registerTask(taskAt(0), at(kRegisteredAt)).has_value());
    const Delay timeoutEnd =
        kRegisteredAt + boot::kHeartbeatTimeout;
    EXPECT_FALSE(monitor_.anyStuck(at(timeoutEnd)));
    EXPECT_TRUE(monitor_.anyStuck(at(timeoutEnd + Delay{1})));
}

// uses-cert: stamp GOLD AE4A-FB7F-3A6C-E5BE
TEST_F(HeartbeatMonitorTest, BeatRestartsTheTimeout)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), at(Delay{0})).has_value());
    ASSERT_TRUE(monitor_.anyStuck(at(boot::kHeartbeatTimeout + Delay{1})));
    ASSERT_TRUE(monitor_.beat(taskAt(0), at(boot::kHeartbeatTimeout + Delay{1}))
                    .has_value());
    EXPECT_FALSE(monitor_.anyStuck(at(boot::kHeartbeatTimeout + Delay{1})));
}

// uses-cert: stamp GOLD E813-49E3-4AEF-2E0D
TEST_F(HeartbeatMonitorTest, OneSilentTaskIsStuckAmongBeatingOnes)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), at(Delay{0})).has_value());
    ASSERT_TRUE(monitor_.registerTask(taskAt(1), at(Delay{0})).has_value());
    ASSERT_TRUE(
        monitor_.beat(taskAt(0), at(boot::kHeartbeatTimeout)).has_value());
    EXPECT_TRUE(monitor_.anyStuck(at(boot::kHeartbeatTimeout + Delay{1})));
}

// uses-cert: stamp GOLD 590E-506E-6133-961F
TEST_F(HeartbeatMonitorTest, StuckTaskRecoversWhenItBeatsAgain)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), at(Delay{0})).has_value());
    ASSERT_TRUE(monitor_.registerTask(taskAt(1), at(Delay{0})).has_value());
    ASSERT_TRUE(
        monitor_.beat(taskAt(0), at(boot::kHeartbeatTimeout)).has_value());
    ASSERT_TRUE(monitor_.beat(taskAt(1), at(boot::kHeartbeatTimeout + Delay{1}))
                    .has_value());
    EXPECT_FALSE(monitor_.anyStuck(at(boot::kHeartbeatTimeout + Delay{1})));
}

// uses-cert: stamp GOLD 86F5-7B04-A428-556F
TEST_F(HeartbeatMonitorTest, BeatOfUnknownTaskIsRefused)
{
    const auto beaten = monitor_.beat(taskAt(0), at(Delay{0}));
    ASSERT_FALSE(beaten.has_value());
    EXPECT_EQ(beaten.error(), boot::MonitorError::UnknownTask);
}

// uses-cert: stamp GOLD C6CF-566C-07D2-6A98
TEST_F(HeartbeatMonitorTest, SameTaskCannotBeRegisteredTwice)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), at(Delay{0})).has_value());
    const auto again = monitor_.registerTask(taskAt(0), at(Delay{0}));
    ASSERT_FALSE(again.has_value());
    EXPECT_EQ(again.error(), boot::MonitorError::AlreadyRegistered);
}

// uses-cert: stamp GOLD 2045-EB5C-1C79-4FFB
TEST_F(HeartbeatMonitorTest, RegistersUpToTheLimitThenRefuses)
{
    for (std::size_t position = 0; position < boot::kMaxSupervisedTasks;
         ++position) {
        ASSERT_TRUE(monitor_.registerTask(taskAt(position), at(Delay{0}))
                        .has_value());
    }
    const auto refused =
        monitor_.registerTask(taskAt(boot::kMaxSupervisedTasks), at(Delay{0}));
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.error(), boot::MonitorError::TableFull);
}

/// The table holds ten tasks: an eleventh one is refused.
// uses-cert: stamp GOLD D1F0-9521-3151-E985
TEST_F(HeartbeatMonitorTest, TenTasksRegisterAndTheEleventhIsRefused)
{
    for (std::size_t position = 0;
         position < boot_test::kExpectedSupervisedTasks; ++position) {
        ASSERT_TRUE(monitor_.registerTask(taskAt(position), at(Delay{0}))
                        .has_value());
    }
    const auto refused = monitor_.registerTask(
        taskAt(boot_test::kExpectedSupervisedTasks), at(Delay{0}));
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.error(), boot::MonitorError::TableFull);
}

/// Every named place is inside the table, and all of them register together.
// uses-cert: stamp GOLD 4832-326F-165A-5B38
TEST_F(HeartbeatMonitorTest, EveryNamedTaskHasAPlaceInTheTable)
{
    using boot::TaskId;
    constexpr auto kTasks = std::to_array<TaskId>(
        {TaskId::Confirm, TaskId::Wifi, TaskId::Ble,
         TaskId::Radio, TaskId::Dsp, TaskId::Bt,
         TaskId::Output, TaskId::Services,
         TaskId::Fs});
    static_assert(kTasks.size() == boot_test::kExpectedTaskPlaces.size());
    for (const TaskId task : kTasks) {
        EXPECT_LT(static_cast<std::size_t>(task), boot::kMaxSupervisedTasks);
        EXPECT_TRUE(monitor_.registerTask(task, at(Delay{0})).has_value());
    }
}

/// Each name keeps the place decided for it.
// uses-cert: stamp GOLD 63B9-278E-052C-F8BA
TEST_F(HeartbeatMonitorTest, NamedTasksHaveTheDecidedPlaces)
{
    using boot::TaskId;
    constexpr auto kTasks = std::to_array<TaskId>(
        {TaskId::Confirm, TaskId::Wifi, TaskId::Ble, TaskId::Radio,
         TaskId::Dsp, TaskId::Bt, TaskId::Output, TaskId::Services,
         TaskId::Fs});
    for (std::size_t index = 0; index < kTasks.size(); ++index) {
        EXPECT_EQ(static_cast<std::size_t>(kTasks[index]),
                  boot_test::kExpectedTaskPlaces.at(index));
    }
}

/// Publishes one beat per round: the beat is recorded first, then the round
/// number is published to the watching thread.
// uses-cert: stamp GOLD 0B86-7B75-1CE1-BCEA
void beatRounds(boot::HeartbeatMonitor& monitor,
                std::atomic<std::uint32_t>& published)
{
    for (std::uint32_t now = 1; now <= boot_test::kConcurrentRounds;
         ++now) {
        EXPECT_TRUE(monitor.beat(taskAt(0), at(Delay{now})).has_value());
        published.store(now, std::memory_order_release);
    }
}

/// Queries the stuck state at each published round, and notes any answer
/// that reports a stuck task.
// uses-cert: stamp GOLD EE9E-333A-5349-B581
void watchPublished(const boot::HeartbeatMonitor& monitor,
                    const std::atomic<std::uint32_t>& published,
                    std::atomic<bool>& stuckSeen)
{
    for (std::uint32_t round = 0; round < boot_test::kConcurrentRounds;
         ++round) {
        const std::uint32_t now =
            published.load(std::memory_order_acquire);
        if (monitor.anyStuck(at(Delay{now}))) {
            stuckSeen.store(true);
        }
    }
}

/// The monitor is shared by the task that beats and the task that watches:
/// every stuck query made while beats are published sees a coherent table,
/// and a task that beats at each published time is never reported stuck.
// uses-cert: stamp GOLD C061-FAE1-AE8C-B6EE
TEST_F(HeartbeatMonitorTest, BeatsAndStuckQueriesAgreeAcrossThreads)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), at(Delay{0})).has_value());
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
// uses-cert: stamp GOLD A2FB-21FE-BD48-0779
TEST_F(HeartbeatMonitorTest, RegistrationAndStuckQueriesAgreeAcrossThreads)
{
    std::thread registrar([this] {
        for (std::size_t position = 0; position < boot::kMaxSupervisedTasks;
             ++position) {
            EXPECT_TRUE(
                monitor_.registerTask(taskAt(position), at(Delay{0}))
                    .has_value());
        }
    });
    std::thread watcher([this] {
        for (std::uint32_t round = 0; round < boot_test::kConcurrentRounds;
             ++round) {
            EXPECT_FALSE(monitor_.anyStuck(at(Delay{0})));
        }
    });
    registrar.join();
    watcher.join();
}
