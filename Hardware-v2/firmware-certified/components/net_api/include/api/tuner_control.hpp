// uses-cert: stamp-file GOLD 2CE4-8625-1821-92AF
/// @file
/// Port through which the HTTP layer reaches the tuner.
#pragma once

#include <cstdint>
#include <expected>
#include <vector>

#include "api/api_constants.hpp"
#include "api/port_failure.hpp"
#include "api/tuner_views.hpp"

namespace api {

/// The tuner. Every call must answer within kPortReplyTimeoutMs, with
/// Timeout past it. No call switches the analog supply on: with the supply
/// off a call that needs it answers AnalogOff. The const calls change
/// nothing.
// uses-cert: stamp GOLD 95F7-BBFE-127B-9521
class ITunerControl {
public:
    /// Lets the concrete port release its resources.
    virtual ~ITunerControl() = default;

    /// The state of the tuner now.
    [[nodiscard]] virtual std::expected<TunerStatusView, PortFailure>
    status() const = 0;

    /// Tunes, and answers the state after it.
    [[nodiscard]] virtual std::expected<TunerStatusView, PortFailure> tune(
        const TuneRequest &request) = 0;

    /// Plays a DAB service.
    [[nodiscard]] virtual std::expected<void, PortFailure> play(
        const PlayRequest &request) = 0;

    /// Seeks an FM station and answers the frequency reached, in kHz.
    [[nodiscard]] virtual std::expected<std::uint32_t, PortFailure> seek(
        SeekDirection direction) = 0;

    /// The programmes of the DAB ensemble.
    [[nodiscard]] virtual std::expected<std::vector<DabServiceView>,
                                        PortFailure>
    services() const = 0;
};

}  // namespace api
