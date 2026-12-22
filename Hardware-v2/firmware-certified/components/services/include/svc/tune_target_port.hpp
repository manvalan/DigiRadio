// uses-cert: stamp-file GOLD 73C5-7F61-2385-1750
/// @file
/// Port that tunes a target; a DAB target with its service is also played.
#pragma once

#include <cstdint>
#include <expected>

#include "svc/station.hpp"

namespace svc {

/// Why a target was not tuned.
enum class TuneError : std::uint8_t { NotReady, AnalogOff, Rejected, Timeout };

/// Tunes the radio without recording a choice of the listener.
// uses-cert: stamp GOLD 9FCC-B3D3-8A45-70ED
class ITuneTarget {
public:
    /// Lets the concrete tuner release its resources.
    virtual ~ITuneTarget() = default;

    /// Tunes the target.
    [[nodiscard]] virtual std::expected<void, TuneError> tune(
        const TuneTarget& target) = 0;
};

}  // namespace svc
