// uses-cert: stamp-file GOLD 798A-D92B-A48B-F777
/// @file
/// The beat of the radio task.

#include "radio_shell/heartbeat_alive.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD A0B3-6E3B-7A5C-7B94
HeartbeatAlive::HeartbeatAlive(boot::HeartbeatMonitor& monitor,
                               boot::TaskId task,
                               const boot::IClock& clock) noexcept
    : monitor_(monitor), task_(task), clock_(clock)
{
}

// uses-cert: stamp GOLD 2756-8FFF-43EF-7671
void HeartbeatAlive::beat()
{
    static_cast<void>(monitor_.beat(task_, clock_.nowMs()));
}

}  // namespace radio_shell
