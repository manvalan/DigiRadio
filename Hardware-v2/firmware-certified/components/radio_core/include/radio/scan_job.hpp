// uses-cert: stamp-file GOLD FEE2-DF56-575D-31CE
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
// uses-cert: stamp GOLD 2EC4-7E95-BB0D-F9C1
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
// uses-cert: stamp GOLD C50B-3115-C658-08C5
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
// uses-cert: stamp GOLD 8450-02CA-A48A-9FFA
class IScanJobFactory {
public:
    /// Lets the concrete factory release its resources.
    virtual ~IScanJobFactory() = default;

    /// The job of the request, owned by the factory and valid until the
    /// next call; null when there is none for it.
    [[nodiscard]] virtual IScanJob* make(const ScanRequest& request) = 0;
};

}  // namespace radio
