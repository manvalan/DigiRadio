// uses-cert: stamp-file GOLD 89AD-EEFD-F1C3-18C7
/// @file
/// The volume of the Bluetooth speaker over the audio controls.
#pragma once

#include <expected>

#include "dsp/audio_controls.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/speaker_level_port.hpp"

namespace dsp {

/// Gives the speaker its volume by the ramp of the master volume, the one the
/// app sets. It does not remember it for the next start.
// uses-cert: stamp GOLD 8D58-F416-4BF1-5097
class RampedSpeakerLevel final : public mixer::ISpeakerLevel {
public:
    /// Uses the controls, which must outlive this object.
    // uses-cert: stamp GOLD 0D12-8901-6D87-C5A3
    explicit RampedSpeakerLevel(AudioControls& controls) noexcept
        : controls_(controls) {}

    /// See AudioControls::setVolume.
    [[nodiscard]] std::expected<void, DspError> set(
        core::VolumeLevel level) override;

private:
    AudioControls& controls_;
};

}  // namespace dsp
