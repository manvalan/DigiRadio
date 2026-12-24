// uses-cert: stamp-file GOLD AC50-7282-F818-EAE4
/// @file
/// The beat of the fs task.
#include "storage_shell/monitor_heartbeat.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD 48C1-7EC4-7AC1-0EE8
void MonitorHeartbeat::beat()
{
    static_cast<void>(monitor_.beat(boot::TaskId::Fs, clock_.now()));
}

}  // namespace storage_shell
