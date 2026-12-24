// uses-cert: stamp-file GOLD 1610-46B2-F46A-C99D
/// @file
/// The fs task in the heartbeat monitor of the board.
#pragma once

#include "boot/heartbeat_monitor.hpp"
#include "core/monotonic_clock.hpp"
#include "storage/heartbeat.hpp"

namespace storage_shell {

/// Turns a sign of life of the storage into a beat of the fs task, which
/// the periodic task registers when it starts.
// uses-cert: stamp GOLD 7BBE-C761-5C45-B8CC
class MonitorHeartbeat final : public storage::IHeartbeat {
public:
    /// The monitor and the clock must outlive this one.
    // uses-cert: stamp GOLD 3EA5-D8DE-A8C6-C91F
    MonitorHeartbeat(boot::HeartbeatMonitor& monitor,
                     const core::IMonotonicClock& clock) noexcept
        : monitor_{monitor}, clock_{clock}
    {
    }

    /// Records a beat now; ignored while the task is not registered.
    void beat() override;

private:
    boot::HeartbeatMonitor& monitor_;
    const core::IMonotonicClock& clock_;
};

}  // namespace storage_shell
