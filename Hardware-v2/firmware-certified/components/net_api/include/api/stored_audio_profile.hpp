// uses-cert: stamp-file GOLD 8A7E-03A2-F87F-1A73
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
// uses-cert: stamp GOLD B247-FE13-1363-39D9
class IStoredAudioProfile {
public:
    /// Lets the concrete port release its resources.
    virtual ~IStoredAudioProfile() = default;

    /// Applies again the saved audio profile: the source in use, through the
    /// selector, its volume and its saved sound. It stores nothing and does
    /// not change which source is in use. Must answer within
    /// kPortReplyTimeoutMs, with Timeout past it.
    [[nodiscard]] virtual std::expected<void, PortFailure> reapply() = 0;
};

}  // namespace api
