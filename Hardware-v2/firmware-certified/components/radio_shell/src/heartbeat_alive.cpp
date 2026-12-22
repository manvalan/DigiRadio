// uses-cert: stamp-file GOLD 16FF-DD9F-B5CD-EE1F
/// @file
/// The beat of the radio task.

#include "radio_shell/heartbeat_alive.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 8E67-2BBC-3C1D-0C7B
HeartbeatAlive::HeartbeatAlive(boot::HeartbeatMonitor& monitor,
                               boot::TaskId task,
                               const core::IMonotonicClock& clock) noexcept
    : monitor_(monitor), task_(task), clock_(clock)
{
}

// uses-cert: stamp GOLD EC9A-2BA8-DF1E-BA52
void HeartbeatAlive::beat()
{
    static_cast<void>(monitor_.beat(task_, clock_.now()));
}

}  // namespace radio_shell
