// uses-cert: stamp-file GOLD B84E-03ED-7DD8-0AF5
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
// uses-cert: stamp GOLD 062C-7E25-1639-2496
class ITuneTarget {
public:
    /// Lets the concrete tuner release its resources.
    virtual ~ITuneTarget() = default;

    /// Tunes the target.
    [[nodiscard]] virtual std::expected<void, TuneError> tune(
        const TuneTarget& target) = 0;
};

}  // namespace svc
