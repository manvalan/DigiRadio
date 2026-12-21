// uses-cert: stamp-file GOLD 48A2-5BA8-68BF-2D84
/// @file
/// Health of the running board, as read by the boot confirmation policy.
#pragma once

#include <cstdint>

namespace boot {

/// Outcome of the last write of the boot history to flash.
enum class HistoryHealth { Ok, WriteFailed };

/// Health of the board at one instant. A plain value: the policy reads it
/// and nothing changes it.
// uses-cert: stamp GOLD 97A1-BBF2-1AA0-FC70
struct HealthSnapshot {
    /// Milliseconds since the boot.
    std::uint32_t uptimeMs;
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
