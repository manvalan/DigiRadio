// uses-cert: stamp-file GOLD 4106-1275-9CF8-95C6
/// @file
/// The radio task in the heartbeat monitor of the board.
#pragma once

#include "core/monotonic_clock.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "core/monotonic_clock.hpp"
#include "radio/alive.hpp"

namespace radio_shell {

/// Turns a sign of life of the radio into a beat of its task. The
/// composition registers the task in the monitor before it starts.
// uses-cert: stamp GOLD FDEA-DFA2-DD90-48C1
class HeartbeatAlive final : public radio::IAlive {
public:
    /// The monitor and the clock must outlive this one.
    HeartbeatAlive(boot::HeartbeatMonitor& monitor,
                   boot::TaskId task,
                   const core::IMonotonicClock& clock) noexcept;

    /// Records a beat now. Ignored while the task is not registered: the
    /// monitor then does not watch it.
    void beat() override;

private:
    boot::HeartbeatMonitor& monitor_;
    boot::TaskId task_;
    const core::IMonotonicClock& clock_;
};

}  // namespace radio_shell
