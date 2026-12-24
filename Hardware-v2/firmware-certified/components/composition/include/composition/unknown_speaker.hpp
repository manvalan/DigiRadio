// uses-cert: stamp-file GOLD 513D-21C1-8A27-5AAE
/// @file
/// Stands in for the speaker state until the Bluetooth side provides it.
#pragma once

#include <optional>

#include "svc/speaker_listening.hpp"

namespace composition {

/// Knows nothing: the idle rule trusts it only for the grace time after
/// the power-on.
// uses-cert: stamp GOLD 31D5-A705-303D-1EC1
class UnknownSpeaker final : public svc::ISpeakerListening {
public:
    /// Always Unknown.
    // uses-cert: stamp GOLD 7A57-544D-B3F8-9DF4
    [[nodiscard]] svc::SpeakerListening state() const override
    {
        return svc::SpeakerListening::Unknown;
    }

    /// Never a time.
    // uses-cert: stamp GOLD 2BDC-C211-7F40-7B51
    [[nodiscard]] std::optional<core::Instant<core::ms>> since()
        const override
    {
        return std::nullopt;
    }
};

}  // namespace composition
