// uses-cert: stamp-file GOLD 8379-F665-427E-4EDE
/// @file
/// A scan asked of the radio task, and the wait for its end.
#pragma once

#include <expected>

#include "api/port_failure.hpp"
#include "core/monotonic_clock.hpp"
#include "radio/scan_ports.hpp"
#include "radio/time_seams.hpp"
#include "radio_api/radio_command_queue.hpp"

namespace radio_api {

/// What a scan call is given. All must outlive it.
// uses-cert: stamp GOLD CC7B-8285-F02A-B135
struct ScanCallPorts {
    /// The way to the radio task.
    IRadioCommandQueue& queue;
    /// The published scan data.
    const radio::IScanSource& source;
    /// The clock the limits are told on.
    const core::IMonotonicClock& clock;
    /// Pause of the calling task.
    radio::IDelay& delay;
};

/// Runs one scan for a caller that waits for it. It reads only the
/// published data while it waits.
// uses-cert: stamp GOLD FCB5-31EC-F9E3-6714
class ScanCall {
public:
    /// The collaborators must outlive the call.
    explicit ScanCall(const ScanCallPorts& ports) noexcept;

    /// Starts the scan and returns its report once it ends, at most limit
    /// later. Past the limit the scan is cancelled: Timeout.
    [[nodiscard]] std::expected<radio::ScanReport, api::PortFailure> run(
        const radio::ScanRequest& request, core::Delay<core::ms> limit);

    /// Like run(), but a job that has not ended within the limit is stopped
    /// and answers what it found, as incomplete.
    [[nodiscard]] std::expected<radio::ScanReport, api::PortFailure>
    runKeepingPartial(const radio::ScanRequest& request,
                      core::Delay<core::ms> limit);

    /// Starts the scan and returns once the radio has taken it, at most
    /// limit later.
    [[nodiscard]] std::expected<void, api::PortFailure> launch(
        const radio::ScanRequest& request, core::Delay<core::ms> limit);

    /// The published scan data.
    [[nodiscard]] const radio::IScanSource& source() const noexcept;

private:
    /// Hands a command to the radio task.
    [[nodiscard]] std::expected<void, api::PortFailure> send(
        const radio::RadioCommand& command, core::Instant<core::ms> until);

    /// Waits for the end of the scan.
    [[nodiscard]] std::expected<radio::ScanReport, api::PortFailure> await(
        core::Instant<core::ms> until);

    ScanCallPorts ports_;
};

}  // namespace radio_api
