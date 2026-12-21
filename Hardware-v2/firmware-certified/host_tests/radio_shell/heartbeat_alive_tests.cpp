// uses-cert: stamp-file GOLD 066F-C258-08BB-6F80
/// @file
/// Host tests of the radio task in the heartbeat monitor.

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "radio_shell/heartbeat_alive.hpp"

namespace {

/// The task under which the radio beats in these tests.
constexpr boot::TaskId kRadio{1};

/// Uptime the test sets.
// uses-cert: stamp GOLD 2049-3885-7570-9842
class SetClock final : public boot::IClock {
public:
    // uses-cert: stamp GOLD 2503-B1E8-1FA8-B364
    [[nodiscard]] std::uint32_t nowMs() const override { return now; }

    std::uint32_t now = 0;
};

// uses-cert: stamp GOLD 6956-E3A3-2332-6B49
TEST(HeartbeatAlive, KeepsTheRegisteredTaskFromBeingStuck)
{
    boot::HeartbeatMonitor monitor;
    SetClock clock;
    radio_shell::HeartbeatAlive alive{monitor, kRadio, clock};
    ASSERT_TRUE(monitor.registerTask(kRadio, clock.now).has_value());
    clock.now = boot::kHeartbeatTimeoutMs;
    alive.beat();
    clock.now += boot::kHeartbeatTimeoutMs;
    EXPECT_FALSE(monitor.anyStuck(clock.now));
    EXPECT_TRUE(monitor.anyStuck(clock.now + 1));
}

// uses-cert: stamp GOLD 51BA-D241-475A-BCEC
TEST(HeartbeatAlive, BeatsOfATaskNotRegisteredChangeNothing)
{
    boot::HeartbeatMonitor monitor;
    SetClock clock;
    radio_shell::HeartbeatAlive alive{monitor, kRadio, clock};
    alive.beat();
    EXPECT_FALSE(monitor.anyStuck(boot::kHeartbeatTimeoutMs + 1));
}

}  // namespace
