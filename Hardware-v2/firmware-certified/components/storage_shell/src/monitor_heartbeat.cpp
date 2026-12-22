// uses-cert: stamp-file GOLD 0430-A171-0449-0452
/// @file
/// The beat of the fs task.
#include "storage_shell/monitor_heartbeat.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD CC54-B564-D001-4F0B
void MonitorHeartbeat::beat()
{
    static_cast<void>(monitor_.beat(boot::TaskId::Fs, clock_.now()));
}

}  // namespace storage_shell
