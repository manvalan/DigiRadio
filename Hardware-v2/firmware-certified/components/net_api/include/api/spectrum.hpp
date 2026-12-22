// uses-cert: stamp-file GOLD 1527-AF08-EC95-8B00
/// @file
/// Port to the band sweep, given by the owner of the radio.
#pragma once

#include <expected>

#include "api/port_failure.hpp"
#include "api/spectrum_views.hpp"

namespace api {

/// Starts and reads the sweep. It goes on by itself after start: neither
/// method waits for it.
// uses-cert: stamp GOLD 2405-641A-9ACF-5992
class ISpectrum {
public:
    /// Lets the concrete port release its resources.
    virtual ~ISpectrum() = default;

    /// The sweep, from memory and within kPortReplyTimeoutMs: no command
    /// reaches the tuner. AnalogOff with the analog section off.
    [[nodiscard]] virtual std::expected<SpectrumView, PortFailure> snapshot()
        const = 0;

    /// Queues a sweep of the band and returns within kPortReplyTimeoutMs.
    /// Busy while a sweep runs, AnalogOff with the analog section off,
    /// Rejected when it cannot be started. It never powers the analog
    /// section.
    [[nodiscard]] virtual std::expected<void, PortFailure> start(
        TunerBand band) = 0;
};

}  // namespace api
