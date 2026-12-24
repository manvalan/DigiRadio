// uses-cert: stamp-file GOLD F2C6-3B0B-157F-3577
/// @file
/// Writes that must not be heard, made under the source mute.

#include "dsp/silent_section.hpp"

#include "dsp/audio_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 7BB0-A713-369A-5FBC
std::expected<void, DspError> SilentSection::close()
{
    return writer_.writeStereo(kSourceMuteCells, kMuteClosed)
        .transform([this] { delay_.waitMs(kSourceMuteSlewMs); });
}

// uses-cert: stamp GOLD 25CB-E626-85F9-31F4
std::expected<void, DspError> SilentSection::reopen()
{
    if (controls_.muteWish() == MuteState::Muted) {
        return {};
    }
    return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
}

/// The failure of the write is the one reported; a second failure here
/// changes nothing, the cells were already closed.
// uses-cert: stamp GOLD 6239-B35F-4481-EBD8
void SilentSection::keepMuted()
{
    static_cast<void>(controls_.mute());
}

}  // namespace dsp
