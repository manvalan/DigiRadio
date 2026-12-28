// uses-cert: stamp-file GOLD CE4D-C345-18C8-9DFA
/// @file
/// Port to the curve of the DAB antenna, given by the owner of the radio.
#pragma once

#include <expected>

#include "api/curve_views.hpp"
#include "api/job_failure.hpp"

namespace api {

/// Starts, reads and ends the curve, and keeps its line. The curve goes on
/// by itself after start: no method waits for it. Only the NVS namespace
/// dr_radio is written, and the line counts from the next start of the
/// chip.
// uses-cert: stamp GOLD 5F85-C5FA-3EB3-BA58
class IAntennaCurve {
public:
    /// Lets the concrete port release its resources.
    virtual ~IAntennaCurve() = default;

    /// The last curve of this boot and the line in use, from memory: no
    /// command reaches the tuner.
    [[nodiscard]] virtual std::expected<CurveJobView, JobFailure> snapshot()
        const = 0;

    /// Queues a curve on the channels, the default ones when none is
    /// given. UnknownChannel, AnalogOff, Busy while another job runs. It
    /// never powers the analog side.
    [[nodiscard]] virtual std::expected<void, JobFailure> start(
        const CurveChannels& channels) = 0;

    /// Stops a curve that runs; the radio goes back to what played. Nothing
    /// to do is not a failure.
    [[nodiscard]] virtual std::expected<void, JobFailure> cancel() = 0;

    /// Saves the line of the last curve: only a complete one of this boot,
    /// NotMeasured otherwise, with nothing written.
    [[nodiscard]] virtual std::expected<VaractorInUseView, JobFailure>
    apply() = 0;

    /// Erases the saved line: the factory constants are in use again.
    [[nodiscard]] virtual std::expected<VaractorInUseView, JobFailure>
    factory() = 0;
};

}  // namespace api
