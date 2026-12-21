// uses-cert: stamp-file GOLD 3A04-9265-A065-4D0E
/// @file
/// Health of the running board, gathered from the live sources and from the
/// boot records. Reading it changes nothing.
#pragma once

#include <expected>

#include "boot/boot_error.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/clock.hpp"
#include "boot/health_report.hpp"
#include "boot/health_source.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "boot/reset_history.hpp"
#include "boot/slot_info.hpp"
#include "boot/slot_table.hpp"
#include "boot/wifi.hpp"
#include "boot_shell/http_server.hpp"

namespace boot_shell {

/// Sources read at every report: the clock, the station, the HTTP server and
/// the heartbeats of the tasks.
// uses-cert: stamp GOLD C3A8-995D-19EE-F25C
struct LiveSources {
    /// Uptime of the board.
    const boot::IClock& clock;
    /// Wi-Fi station.
    const boot::IWifi& wifi;
    /// HTTP server, which tells whether it has answered.
    const HttpServer& http;
    /// Heartbeats of the supervised tasks.
    const boot::HeartbeatMonitor& tasks;
};

/// Records read at every report: the guard, the reset history and the slots.
// uses-cert: stamp GOLD 943C-FB6F-E12A-46CE
struct RecordSources {
    /// Guard whose last counter write is reported, and whose stable mark is
    /// the confirmed flag.
    const boot::BootLoopGuard& guard;
    /// Reset cause and abnormal-reset counter.
    const boot::IResetHistory& history;
    /// Slot table: the running index is read, the slots are refreshed.
    boot::ISlotTable& slots;
};

/// What the slots held at the last refresh. The flash is scanned only at a
/// refresh, never at every health read.
// uses-cert: stamp GOLD EB2A-3630-6ED8-2910
struct SlotFacts {
    /// Content of the slot the firmware runs from.
    boot::SlotContent runningContent = boot::SlotContent::Empty;
    /// True when a safe image sits on the slot that is not running.
    bool safeSlotAvailable = false;
};

/// Reports the health of the board. The live values are read at each report;
/// the slot facts are refreshed by a command, so that a health read never
/// scans the flash.
// uses-cert: stamp GOLD 6FE7-DA22-DE13-3CB3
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

    LiveSources live_;
    RecordSources records_;
    SlotFacts facts_;
};

}  // namespace boot_shell
