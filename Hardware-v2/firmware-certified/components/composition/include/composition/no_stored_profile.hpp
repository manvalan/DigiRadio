// uses-cert: stamp-file GOLD 90C7-102B-5293-6E1D
/// @file
/// The saved audio profile of an image that keeps none yet.
#pragma once

#include <expected>

#include "api/port_failure.hpp"
#include "api/stored_audio_profile.hpp"

namespace composition {

/// Stands for api::IStoredAudioProfile until the sound profiles are
/// composed: there is nothing saved to apply again, so a station recall
/// leaves the sound as it is and goes on.
// uses-cert: stamp GOLD F460-D8D2-0A68-9448
class NoStoredProfile final : public api::IStoredAudioProfile {
public:
    /// Succeeds with nothing sent to the DSP.
    [[nodiscard]] std::expected<void, api::PortFailure> reapply() override;
};

}  // namespace composition
