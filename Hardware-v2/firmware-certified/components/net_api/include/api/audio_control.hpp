// uses-cert: stamp-file GOLD BEE3-B095-30E4-5675
/// @file
/// Port through which the HTTP layer reaches the audio processing.
#pragma once

#include <expected>

#include "api/api_constants.hpp"
#include "api/audio_views.hpp"
#include "api/port_failure.hpp"

namespace api {

/// The audio processing. Every call must answer within kPortReplyTimeoutMs,
/// with Timeout past it. No call switches the analog supply on: with the
/// supply off a call that needs it answers AnalogOff. The const calls change
/// nothing.
// uses-cert: stamp GOLD A29C-73B1-811F-65C2
class IAudioControl {
public:
    /// Lets the concrete port release its resources.
    virtual ~IAudioControl() = default;

    /// The profile in use.
    [[nodiscard]] virtual std::expected<AudioProfileView, PortFailure>
    profile() const = 0;

    /// Applies and stores a whole profile.
    [[nodiscard]] virtual std::expected<void, PortFailure> apply(
        const AudioProfileView &profile) = 0;
};

}  // namespace api
