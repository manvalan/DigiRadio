// uses-cert: stamp-file GOLD A301-3728-3BF2-26FB
/// @file
/// Port through which the HTTP layer reaches the tuner.
#pragma once

#include <cstdint>
#include <expected>
#include <vector>

#include "api/api_constants.hpp"
#include "api/port_failure.hpp"
#include "api/tuner_views.hpp"
#include "core/quantity.hpp"

namespace api {

/// The tuner. Every call must answer within kPortReplyTimeoutMs, with
/// Timeout past it; seek alone takes a deadline of its own. No call switches
/// the analog supply on: with the supply off a call that needs it answers
/// AnalogOff. The const calls change nothing.
// uses-cert: stamp GOLD D3F3-0B60-BDEE-1387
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

    /// Seeks an FM station and answers the frequency reached. It blocks up
    /// to `within`, past the contract of the other calls: at the deadline it
    /// stops the seek, goes back to the frequency it had and answers
    /// TuneFailed.
    [[nodiscard]] virtual std::expected<core::Frequency<core::kHz>,
                                        PortFailure>
    seek(SeekDirection direction, core::Delay<core::ms> within) = 0;

    /// The programmes of the DAB ensemble.
    [[nodiscard]] virtual std::expected<std::vector<DabServiceView>,
                                        PortFailure>
    services() const = 0;
};

}  // namespace api
