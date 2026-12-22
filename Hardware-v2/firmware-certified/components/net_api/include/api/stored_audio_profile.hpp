// uses-cert: stamp-file GOLD 8F32-DD01-A9F6-4812
/// @file
/// Port through which the HTTP layer brings back the saved audio profile.
#pragma once

#include <expected>

#include "api/api_constants.hpp"
#include "api/port_failure.hpp"

namespace api {

/// The saved audio profile of the source in use, as needed after a station
/// recall. The call must answer within kPortReplyTimeoutMs, with Timeout
/// past it. It never switches the analog supply on: with the supply off it
/// answers AnalogOff.
// uses-cert: stamp GOLD BE00-30B0-0334-6213
class IStoredAudioProfile {
public:
    /// Lets the concrete port release its resources.
    virtual ~IStoredAudioProfile() = default;

    /// Applies again the saved audio profile: the source in use, through the
    /// selector, and its saved sound. It leaves the listener's volume as it
    /// is, stores nothing and does not change which source is in use. Must
    /// answer within
    /// kPortReplyTimeoutMs, with Timeout past it.
    [[nodiscard]] virtual std::expected<void, PortFailure> reapply() = 0;
};

}  // namespace api
