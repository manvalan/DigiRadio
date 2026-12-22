// uses-cert: stamp-file GOLD BC32-8CF3-F442-C169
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
/// Timeout past it, except seek(), which is given its own deadline. No call
/// switches the analog supply on: with the supply off a call that needs it
/// answers AnalogOff. The const calls change nothing.
// uses-cert: stamp GOLD D35C-ACF5-1C23-B23E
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

    /// Seeks an FM station and answers the frequency reached. TuneFailed
    /// when none is found by the deadline, counted from the call; the
    /// frequency of before is then tuned again.
    [[nodiscard]] virtual std::expected<core::Frequency<core::kHz>, PortFailure>
    seek(SeekDirection direction, core::Delay<core::ms> deadline) = 0;

    /// The programmes of the DAB ensemble.
    [[nodiscard]] virtual std::expected<std::vector<DabServiceView>,
                                        PortFailure>
    services() const = 0;
};

}  // namespace api
