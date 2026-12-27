// uses-cert: stamp-file GOLD 3F17-1161-D03B-58AA
/// @file
/// GET and PUT /api/alarms over the saved alarms and the station list.
#pragma once

#include <atomic>
#include <cstdint>
#include <expected>
#include <mutex>
#include <string_view>

#include "api/alarm_table_codec.hpp"
#include "api/alarm_table_fault.hpp"
#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"
#include "core/monotonic_clock.hpp"
#include "svc/alarm_store_port.hpp"
#include "svc/clock_view.hpp"
#include "svc/station_store_port.hpp"

namespace api {

/// The ports the alarm table reads and writes; all must outlive it.
// uses-cert: stamp GOLD 1F2A-D4E0-18D4-A904
struct AlarmTablePorts {
    /// The saved alarms.
    svc::IAlarmStore& alarms;
    /// The station list the presets are positions in.
    const svc::IStationStore& stations;
    /// The time of the device.
    const svc::IClockView& clock;
    /// The instant the time is read at.
    const core::IMonotonicClock& time;
};

/// The alarm table of the app.
///
/// GET answers the table (see AlarmTableCodec). The preset of a row is the
/// position of the first station of the list that tunes what the alarm
/// keeps: with two stations alike, the first one. A row whose station left
/// the list has no preset.
///
/// PUT takes the whole table and answers the GET after it. A body naming a
/// "revision" other than the current one is 409 alarms_changed and writes
/// nothing; a body without "revision" always wins. The revision lives in
/// RAM, starts at 0 at each start and grows by one at each table saved, so
/// after a restart an app that kept an old one may match again. The station
/// list must be Loaded (503 stations_not_loaded); a failed save is 503
/// persist_failed and leaves the table as it was.
/// Every refusal is told by alarmFaultResponse.
// uses-cert: stamp GOLD E24F-A468-3FE7-95D5
class AlarmTableEndpoint final : public boot::IEndpoint {
public:
    /// Serves the route over the ports; the gate must outlive it too.
    // uses-cert: stamp GOLD D4C4-4A0B-CEF7-2543
    AlarmTableEndpoint(const AlarmTablePorts& ports,
                       const ICommandGate& gate) noexcept
        : ports_(ports), gate_(gate)
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse read(
        const boot::HttpRequest& request) const;
    [[nodiscard]] boot::HttpResponse write(const boot::HttpRequest& request);
    /// Reads the body and saves the table it holds.
    [[nodiscard]] std::expected<void, AlarmTableFault> store(
        std::string_view body);
    /// Saves the table under the lock, once admitted.
    [[nodiscard]] std::expected<void, AlarmTableFault> change(
        const AlarmTableChange& wanted);
    /// The revision named is the current one and the station list is
    /// loaded.
    [[nodiscard]] std::expected<void, AlarmTableFault> admit(
        const AlarmTableChange& wanted) const;
    [[nodiscard]] boot::HttpResponse table() const;

    AlarmTablePorts ports_;
    const ICommandGate& gate_;
    std::atomic<std::int64_t> revision_{0};
    /// Keeps the check of the revision and the save in one step.
    std::mutex writing_;
};

}  // namespace api
