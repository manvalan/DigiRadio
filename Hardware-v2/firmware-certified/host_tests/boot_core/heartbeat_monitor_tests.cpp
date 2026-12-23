// uses-cert: stamp-file GOLD 342D-6A73-B980-273A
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

// uses-cert: stamp GOLD 84EE-3FE6-71EF-9A8F
TEST_F(HeartbeatMonitorTest, NoTaskSupervisedIsNeverStuck)
{
    EXPECT_FALSE(monitor_.anyStuck(at(boot::kHeartbeatTimeout * 2)));
}

// uses-cert: stamp GOLD B447-6D34-916E-2A4C
TEST_F(HeartbeatMonitorTest, SilentTaskIsNotStuckAtTheTimeout)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), at(Delay{0})).has_value());
    EXPECT_FALSE(monitor_.anyStuck(at(boot::kHeartbeatTimeout)));
}

// uses-cert: stamp GOLD 5F45-5495-79A3-BEAA
TEST_F(HeartbeatMonitorTest, SilentTaskIsStuckOneMillisecondPastTheTimeout)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), at(Delay{0})).has_value());
    EXPECT_TRUE(monitor_.anyStuck(at(boot::kHeartbeatTimeout + Delay{1})));
}

// uses-cert: stamp GOLD 5B12-54CF-3E3A-1F51
TEST_F(HeartbeatMonitorTest, NeverBeatenTaskCountsFromItsRegistration)
{
    ASSERT_TRUE(
        monitor_.registerTask(taskAt(0), at(kRegisteredAt)).has_value());
    const Delay timeoutEnd =
        kRegisteredAt + boot::kHeartbeatTimeout;
    EXPECT_FALSE(monitor_.anyStuck(at(timeoutEnd)));
    EXPECT_TRUE(monitor_.anyStuck(at(timeoutEnd + Delay{1})));
}

// uses-cert: stamp GOLD 36C5-1823-CBDE-4522
TEST_F(HeartbeatMonitorTest, BeatRestartsTheTimeout)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), at(Delay{0})).has_value());
    ASSERT_TRUE(monitor_.anyStuck(at(boot::kHeartbeatTimeout + Delay{1})));
    ASSERT_TRUE(monitor_.beat(taskAt(0), at(boot::kHeartbeatTimeout + Delay{1}))
                    .has_value());
    EXPECT_FALSE(monitor_.anyStuck(at(boot::kHeartbeatTimeout + Delay{1})));
}

// uses-cert: stamp GOLD A68D-93BD-85C3-1186
TEST_F(HeartbeatMonitorTest, OneSilentTaskIsStuckAmongBeatingOnes)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), at(Delay{0})).has_value());
    ASSERT_TRUE(monitor_.registerTask(taskAt(1), at(Delay{0})).has_value());
    ASSERT_TRUE(
        monitor_.beat(taskAt(0), at(boot::kHeartbeatTimeout)).has_value());
    EXPECT_TRUE(monitor_.anyStuck(at(boot::kHeartbeatTimeout + Delay{1})));
}

// uses-cert: stamp GOLD 0C94-4B12-B645-E732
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

// uses-cert: stamp GOLD 1FD7-FD58-1C69-6037
TEST_F(HeartbeatMonitorTest, BeatOfUnknownTaskIsRefused)
{
    const auto beaten = monitor_.beat(taskAt(0), at(Delay{0}));
    ASSERT_FALSE(beaten.has_value());
    EXPECT_EQ(beaten.error(), boot::MonitorError::UnknownTask);
}

// uses-cert: stamp GOLD 1C59-C7D0-F1F2-3DC5
TEST_F(HeartbeatMonitorTest, SameTaskCannotBeRegisteredTwice)
{
    ASSERT_TRUE(monitor_.registerTask(taskAt(0), at(Delay{0})).has_value());
    const auto again = monitor_.registerTask(taskAt(0), at(Delay{0}));
    ASSERT_FALSE(again.has_value());
    EXPECT_EQ(again.error(), boot::MonitorError::AlreadyRegistered);
}

// uses-cert: stamp GOLD C65A-7605-14D1-6BA4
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
// uses-cert: stamp GOLD A708-D61C-3F75-4771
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
// uses-cert: stamp GOLD 9DCB-3A1A-42E8-F403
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
// uses-cert: stamp GOLD C229-2A31-A8F8-6D76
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
// uses-cert: stamp GOLD 31C8-FA0E-A5EA-4F54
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
// uses-cert: stamp GOLD FDD6-840F-DF06-F684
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
// uses-cert: stamp GOLD 42A6-FEF9-33FA-9966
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
// uses-cert: stamp GOLD BD7F-01A8-E97B-BDF1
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

// uses-cert: stamp GOLD BFF0-772C-2785-A3AD
TEST_F(HeartbeatMonitorTest, LongestSilenceIsUnknownWithoutABeat)
{
    EXPECT_FALSE(monitor_.longestSilence(boot::TaskId::Fs));
    ASSERT_TRUE(monitor_.registerTask(boot::TaskId::Fs, at(kRegisteredAt)));
    EXPECT_FALSE(monitor_.longestSilence(boot::TaskId::Fs));
}

// uses-cert: stamp GOLD 7CB3-059C-0485-B711
TEST_F(HeartbeatMonitorTest, KeepsTheLongestSilenceNotTheLast)
{
    const Delay longGap = boot::kHeartbeatTimeout * 2;
    const Delay shortGap{1};
    ASSERT_TRUE(monitor_.registerTask(boot::TaskId::Fs, at(kRegisteredAt)));
    const auto first = at(kRegisteredAt) + longGap;
    ASSERT_TRUE(monitor_.beat(boot::TaskId::Fs, first));
    ASSERT_TRUE(monitor_.beat(boot::TaskId::Fs, first + shortGap));
    EXPECT_EQ(monitor_.longestSilence(boot::TaskId::Fs), longGap);
}
