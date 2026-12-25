// uses-cert: stamp-file GOLD 03FC-04F3-E98D-555D
/// @file
/// The volume of the Bluetooth speaker over the audio controls.

#include "dsp/ramped_speaker_level.hpp"

#include "dsp/strip_writer_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD B1B6-858D-D9CF-5B32
std::expected<void, DspError> RampedSpeakerLevel::set(core::VolumeLevel level)
{
    return controls_.setVolume(
        level.value().value() / mixer::kTenthsPerDecibel);
}

}  // namespace dsp
