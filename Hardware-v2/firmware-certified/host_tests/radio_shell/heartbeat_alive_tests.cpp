// uses-cert: stamp-file GOLD BE13-B898-6228-B3A5
/// @file
/// Host tests of the radio task in the heartbeat monitor.

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "core/monotonic_clock.hpp"
#include "radio_shell/heartbeat_alive.hpp"

namespace {

/// The task under which the radio beats in these tests.
constexpr boot::TaskId kRadio{1};

/// Uptime the test sets.
// uses-cert: stamp GOLD FD68-D8EE-2130-F765
class SetClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD 19BC-7461-F939-BE7F
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return at;
    }

    core::Instant<core::ms> at{core::Delay<core::ms>{0}};
};

// uses-cert: stamp GOLD ED1B-0746-084C-75B3
TEST(HeartbeatAlive, KeepsTheRegisteredTaskFromBeingStuck)
{
    boot::HeartbeatMonitor monitor;
    SetClock clock;
    radio_shell::HeartbeatAlive alive{monitor, kRadio, clock};
    ASSERT_TRUE(monitor.registerTask(kRadio, clock.at).has_value());
    clock.at = clock.at + boot::kHeartbeatTimeout;
    alive.beat();
    clock.at = clock.at + boot::kHeartbeatTimeout;
    EXPECT_FALSE(monitor.anyStuck(clock.at));
    EXPECT_TRUE(monitor.anyStuck(clock.at + core::Delay<core::ms>{1}));
}

// uses-cert: stamp GOLD 700F-5FBE-CAE4-2C2D
TEST(HeartbeatAlive, BeatsOfATaskNotRegisteredChangeNothing)
{
    boot::HeartbeatMonitor monitor;
    SetClock clock;
    radio_shell::HeartbeatAlive alive{monitor, kRadio, clock};
    alive.beat();
    EXPECT_FALSE(monitor.anyStuck(clock.at + boot::kHeartbeatTimeout +
                                  core::Delay<core::ms>{1}));
}

}  // namespace
