// uses-cert: stamp-file GOLD 6FB5-FC62-CC03-8106
/// @file
/// Mute of the Bluetooth output.

#include "dsp/output_mute.hpp"

#include "dsp/audio_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 2986-107E-61D5-0E55
std::expected<void, DspError> OutputMute::set(MuteState state)
{
    const auto word = state == MuteState::Muted ? kMuteClosed : kMuteOpen;
    return writer_.writeStereo(kOutputMuteCells, word);
}

}  // namespace dsp
