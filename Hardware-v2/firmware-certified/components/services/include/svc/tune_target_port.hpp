// uses-cert: stamp-file GOLD F15B-1500-7645-240E
/// @file
/// Port that tunes a target; a DAB target with its service is also played.
#pragma once

#include <cstdint>
#include <expected>

#include "svc/station.hpp"

namespace svc {

/// Why a target was not tuned. Busy: a seek or a scan holds the radio,
/// ask again once it ends.
enum class TuneError : std::uint8_t {
    NotReady,
    AnalogOff,
    Rejected,
    Timeout,
    Busy,
};

/// Tunes the radio without recording a choice of the listener.
// uses-cert: stamp GOLD D6A5-1F40-D1B3-8313
class ITuneTarget {
public:
    /// Lets the concrete tuner release its resources.
    virtual ~ITuneTarget() = default;

    /// Tunes the target.
    [[nodiscard]] virtual std::expected<void, TuneError> tune(
        const TuneTarget& target) = 0;

    /// Tunes the target after a wait for a scan, unless the radio is on a
    /// channel already: the person, or the scan giving back what played,
    /// put it there, and it stays. Busy while the scan still runs.
    [[nodiscard]] virtual std::expected<void, TuneError> rejoin(
        const TuneTarget& target) = 0;
};

}  // namespace svc
