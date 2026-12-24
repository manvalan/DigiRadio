// uses-cert: stamp-file GOLD B997-4254-D617-C775
/// @file
/// The beat of the radio task.

#include "radio_shell/heartbeat_alive.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 2D12-DB3E-6560-0B00
HeartbeatAlive::HeartbeatAlive(boot::HeartbeatMonitor& monitor,
                               boot::TaskId task,
                               const core::IMonotonicClock& clock) noexcept
    : monitor_(monitor), task_(task), clock_(clock)
{
}

// uses-cert: stamp GOLD 6215-B145-6E91-C410
void HeartbeatAlive::beat()
{
    static_cast<void>(monitor_.beat(task_, clock_.now()));
}

}  // namespace radio_shell
