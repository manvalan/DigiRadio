// uses-cert: stamp-file GOLD 35A5-0987-C51C-42B1
/// @file
/// Health of the running board, as read by the boot confirmation policy.
#pragma once

#include "core/point.hpp"

namespace boot {

/// Outcome of the last write of the boot history to flash.
enum class HistoryHealth { Ok, WriteFailed };

/// Health of the board at one instant. A plain value: the policy reads it
/// and nothing changes it.
// uses-cert: stamp GOLD 0862-78BB-9513-27EC
struct HealthSnapshot {
    /// Instant of the reading, which is the uptime.
    core::Instant<core::ms> uptime{core::Delay<core::ms>{0}};
    /// True while the Wi-Fi station holds a connection.
    bool wifiConnected;
    /// True when the HTTP server answered the loopback probe.
    bool httpResponding;
    /// True when a supervised task has stopped sending heartbeats.
    bool taskStuck;
    /// Outcome of the last write of the boot history.
    HistoryHealth historyWrite;
};

}  // namespace boot
