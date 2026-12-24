// uses-cert: stamp-file GOLD 1FD7-45C9-27C1-091E
/// @file
/// Stands in for the speaker state until the Bluetooth side provides it.
#pragma once

#include <optional>

#include "svc/speaker_listening.hpp"

namespace composition {

/// Knows nothing: the idle rule trusts it only for the grace time after
/// the power-on.
// uses-cert: stamp GOLD 6B47-EF16-757A-72F2
class UnknownSpeaker final : public svc::ISpeakerListening {
public:
    /// Always Unknown.
    // uses-cert: stamp GOLD 524C-342D-9B95-440C
    [[nodiscard]] svc::SpeakerListening state() const override
    {
        return svc::SpeakerListening::Unknown;
    }

    /// Never a time.
    // uses-cert: stamp GOLD 1D08-F035-74AB-958D
    [[nodiscard]] std::optional<core::Instant<core::ms>> since()
        const override
    {
        return std::nullopt;
    }
};

}  // namespace composition
