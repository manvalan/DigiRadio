// uses-cert: stamp-file GOLD 7015-2B85-C853-6B62
/// @file
/// The radio task in the heartbeat monitor of the board.
#pragma once

#include "boot/clock.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "radio/alive.hpp"

namespace radio_shell {

/// Turns a sign of life of the radio into a beat of its task. The
/// composition registers the task in the monitor before it starts.
// uses-cert: stamp GOLD 534D-08D1-A236-B9EB
class HeartbeatAlive final : public radio::IAlive {
public:
    /// The monitor and the clock must outlive this one.
    HeartbeatAlive(boot::HeartbeatMonitor& monitor,
                   boot::TaskId task,
                   const boot::IClock& clock) noexcept;

    /// Records a beat now. Ignored while the task is not registered: the
    /// monitor then does not watch it.
    void beat() override;

private:
    boot::HeartbeatMonitor& monitor_;
    boot::TaskId task_;
    const boot::IClock& clock_;
};

}  // namespace radio_shell
