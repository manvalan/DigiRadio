// uses-cert: stamp-file GOLD 7B08-C9AC-F61D-2DF2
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
// uses-cert: stamp GOLD 56B9-E293-CE34-C4CD
class SetClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD 1D57-E4DC-CA6B-B97B
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return at;
    }

    core::Instant<core::ms> at{core::Delay<core::ms>{0}};
};

// uses-cert: stamp GOLD 11AF-65D8-6B94-C86A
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

// uses-cert: stamp GOLD 4BA9-928F-CC31-2464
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
