// uses-cert: stamp-file GOLD 1248-AD8D-FC8D-C6FA
/// @file
/// Health of the running board, gathered from the live sources and from the
/// boot records. Reading it changes nothing.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "boot/ble_status.hpp"
#include "boot/boot_error.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/boot_state_query.hpp"
#include "boot/credential_presence.hpp"
#include "boot/health_report.hpp"
#include "boot/health_source.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "boot/network_stack_status.hpp"
#include "boot/reset_history.hpp"
#include "boot/slot_info.hpp"
#include "boot/slot_table.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_roaming.hpp"
#include "boot/wifi_status.hpp"
#include "boot_shell/http_server.hpp"
#include "core/monotonic_clock.hpp"

namespace boot_shell {

/// Sources read at every report: the clock, the station, the HTTP server and
/// the heartbeats of the tasks.
// uses-cert: stamp GOLD ECA5-2C89-7DF3-949A
struct LiveSources {
    /// Uptime of the board.
    const core::IMonotonicClock& clock;
    /// Wi-Fi station.
    const boot::IWifi& wifi;
    /// HTTP server, which tells whether it has answered.
    const HttpServer& http;
    /// Heartbeats of the supervised tasks.
    const boot::HeartbeatMonitor& tasks;
    /// Link of the station: the node it is joined to.
    const boot::IWifiRoaming& radio;
    /// What the Wi-Fi task published: the moves and failures of the roaming.
    const boot::WifiStatusCell& wifiStatus;
    /// Where the maintenance BLE is.
    const boot::BleStatusCell& ble;
};

/// Records read at every report: the guard, the reset history and the slots.
// uses-cert: stamp GOLD FDE0-B2B8-4562-C899
struct RecordSources {
    /// Guard whose last counter write is reported.
    const boot::BootLoopGuard& guard;
    /// Reset cause and abnormal-reset counter.
    const boot::IResetHistory& history;
    /// Slot table: the running index is read, the slots are refreshed.
    boot::ISlotTable& slots;
    /// State of the running image, which gives the confirmed flag.
    const boot::IBootStateQuery& image;
    /// Whether the start found Wi-Fi credentials.
    const boot::CredentialPresenceCell& credentials;
    /// Whether the network stack started.
    const boot::NetworkStackStatusCell& stack;
};

/// What the slots held at the last refresh. The flash is scanned only at a
/// refresh, never at every health read.
// uses-cert: stamp GOLD 9A6F-ADA8-70E1-95E5
struct ShellSlotFacts {
    /// Content of the slot the firmware runs from.
    boot::SlotContent runningContent = boot::SlotContent::Empty;
    /// True when a safe image sits on the slot that is not running.
    bool safeSlotAvailable = false;
};

/// Reports the health of the board. The live values are read at each report;
/// the slot facts are refreshed by a command, so that a health read never
/// scans the flash.
// uses-cert: stamp GOLD CA65-E379-2014-06BF
class BoardHealthSource final : public boot::IHealthSource {
public:
    /// Reads the sources it is given, which must outlive the source.
    BoardHealthSource(LiveSources live, RecordSources records) noexcept;

    /// Health of the board at the moment of the read.
    [[nodiscard]] boot::HealthReport report() const override;

    /// Scans the running and the other slot and keeps what they hold.
    [[nodiscard]] std::expected<void, boot::BootError> refreshSlotFacts();

private:
    [[nodiscard]] boot::HealthSnapshot snapshot() const;
    [[nodiscard]] boot::HistoryHealth historyHealth() const;
    [[nodiscard]] std::optional<std::uint8_t> abnormalCount() const;
    [[nodiscard]] std::optional<boot::HistoryError> historyError() const;
    [[nodiscard]] bool isConfirmed() const;

    LiveSources live_;
    RecordSources records_;
    ShellSlotFacts facts_;
};

}  // namespace boot_shell
