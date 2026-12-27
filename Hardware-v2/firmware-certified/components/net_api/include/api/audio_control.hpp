// uses-cert: stamp-file GOLD 2B32-F976-8794-DC82
/// @file
/// Port through which the HTTP layer reaches the audio processing.
#pragma once

#include <expected>

#include "api/api_constants.hpp"
#include "api/audio_views.hpp"
#include "api/port_failure.hpp"

namespace api {

/// The source a request leaves the radio on once it is done.
// uses-cert: stamp GOLD 17F4-7E9F-2128-7C83
struct SourceAfter {
    /// As the app names it.
    AudioSource source;
};

/// The audio processing. Every call must answer within kPortReplyTimeoutMs,
/// with Timeout past it. No call switches the analog supply on: with the
/// supply off a call that needs it answers AnalogOff. The const calls change
/// nothing.
// uses-cert: stamp GOLD F58F-D729-E1D5-28A4
class IAudioControl {
public:
    /// Lets the concrete port release its resources.
    virtual ~IAudioControl() = default;

    /// The profile in use.
    [[nodiscard]] virtual std::expected<AudioProfileView, PortFailure>
    profile() const = 0;

    /// Applies and stores a whole profile, which ends the request.
    // uses-cert: stamp GOLD FDAC-8213-53D5-D4D7
    [[nodiscard]] std::expected<void, PortFailure> apply(
        const AudioProfileView &profile)
    {
        return applyEndingOn(profile, {profile.source});
    }

    /// Applies and stores a whole profile of a request that ends on
    /// `after`: not the profile's source when the caller changes the source
    /// itself once this has succeeded.
    [[nodiscard]] virtual std::expected<void, PortFailure> applyEndingOn(
        const AudioProfileView &profile, SourceAfter after) = 0;
};

}  // namespace api
