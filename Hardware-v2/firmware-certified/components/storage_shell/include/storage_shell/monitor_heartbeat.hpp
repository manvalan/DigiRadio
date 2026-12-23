// uses-cert: stamp-file GOLD E25C-1BFD-5593-0FA5
/// @file
/// The fs task in the heartbeat monitor of the board.
#pragma once

#include "boot/heartbeat_monitor.hpp"
#include "core/monotonic_clock.hpp"
#include "storage/heartbeat.hpp"

namespace storage_shell {

/// Turns a sign of life of the storage into a beat of the fs task, which
/// the periodic task registers when it starts.
// uses-cert: stamp GOLD 8CB5-B21F-BCE5-187C
class MonitorHeartbeat final : public storage::IHeartbeat {
public:
    /// The monitor and the clock must outlive this one.
    // uses-cert: stamp GOLD 0D54-F85D-BD7C-DD50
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
