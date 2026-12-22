// uses-cert: stamp-file GOLD 2F2C-67A0-4B93-703B
/// @file
/// Host tests of the radio task in the heartbeat monitor.

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "radio_shell/heartbeat_alive.hpp"

namespace {

/// The task under which the radio beats in these tests.
constexpr boot::TaskId kRadio{1};

/// Uptime the test sets.
// uses-cert: stamp GOLD 9002-C167-048C-AF86
class SetClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD 57CE-A389-EA86-9B63
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return instant;
    }

    core::Instant<core::ms> instant{core::Delay<core::ms>{0}};
};

// uses-cert: stamp GOLD ABF9-9251-A435-853A
TEST(HeartbeatAlive, KeepsTheRegisteredTaskFromBeingStuck)
{
    boot::HeartbeatMonitor monitor;
    SetClock clock;
    radio_shell::HeartbeatAlive alive{monitor, kRadio, clock};
    ASSERT_TRUE(monitor.registerTask(kRadio, clock.instant).has_value());
    clock.instant = clock.instant + boot::kHeartbeatTimeout;
    alive.beat();
    clock.instant = clock.instant + boot::kHeartbeatTimeout;
    EXPECT_FALSE(monitor.anyStuck(clock.instant));
    EXPECT_TRUE(monitor.anyStuck(clock.instant + core::Delay<core::ms>{1}));
}

// uses-cert: stamp GOLD 6154-AC7B-C199-C4A7
TEST(HeartbeatAlive, BeatsOfATaskNotRegisteredChangeNothing)
{
    boot::HeartbeatMonitor monitor;
    SetClock clock;
    radio_shell::HeartbeatAlive alive{monitor, kRadio, clock};
    alive.beat();
    EXPECT_FALSE(monitor.anyStuck(
        clock.instant + boot::kHeartbeatTimeout + core::Delay<core::ms>{1}));
}

}  // namespace
