// uses-cert: stamp-file GOLD 7DC3-F382-BE97-470E
/// @file
/// Mute of the Bluetooth output.

#include "dsp/output_mute.hpp"

#include "dsp/audio_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 6F2E-E73D-7ACE-E765
std::expected<void, DspError> OutputMute::set(MuteState state)
{
    const auto word = state == MuteState::Muted ? kMuteClosed : kMuteOpen;
    return writer_.writeStereo(kOutputMuteCells, word);
}

}  // namespace dsp
