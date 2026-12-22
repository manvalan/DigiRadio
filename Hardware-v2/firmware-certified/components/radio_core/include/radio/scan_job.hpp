// uses-cert: stamp-file GOLD 09AC-49A3-5E11-D2BD
/// @file
/// A long operation done in turns, and what it works with.
#pragma once

#include "core/monotonic_clock.hpp"
#include "radio/radio_hardware.hpp"
#include "radio/scan_box.hpp"
#include "radio/scan_types.hpp"
#include "radio/station_identity.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// What a job works with. All must outlive the job.
// uses-cert: stamp GOLD 1ACF-BAF3-EDFA-CA80
struct ScanContext {
    /// The chip.
    RadioHardware& radio;
    /// The published data.
    ScanBox& box;
    /// Time.
    const core::IMonotonicClock& clock;
    /// Pauses; they must show the task is alive.
    IDelay& delay;
    /// RDS of the tuned station.
    IStationIdentity& identity;
};

/// One long operation. step() does a short piece of it, so that commands
/// get their turn in between.
// uses-cert: stamp GOLD 6170-3B63-DDE1-81E3
class IScanJob {
public:
    /// Lets the concrete job release its resources.
    virtual ~IScanJob() = default;

    /// Does the next piece.
    virtual StepStatus step() = 0;

    /// Stops what the chip is doing for the job.
    virtual void abort() noexcept = 0;

    /// How far the job went.
    [[nodiscard]] virtual ScanTally tally() const noexcept = 0;
};

/// Makes the job of a request.
// uses-cert: stamp GOLD 1CD6-B273-94E5-D272
class IScanJobFactory {
public:
    /// Lets the concrete factory release its resources.
    virtual ~IScanJobFactory() = default;

    /// The job of the request, owned by the factory and valid until the
    /// next call; null when there is none for it.
    [[nodiscard]] virtual IScanJob* make(const ScanRequest& request) = 0;
};

}  // namespace radio
