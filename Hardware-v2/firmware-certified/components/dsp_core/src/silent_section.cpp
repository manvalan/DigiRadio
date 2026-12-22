// uses-cert: stamp-file GOLD 1496-0CB2-9781-11D5
/// @file
/// Writes that must not be heard, made under the source mute.

#include "dsp/silent_section.hpp"

#include "dsp/audio_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 0B89-B731-E452-7535
std::expected<void, DspError> SilentSection::close()
{
    return writer_.writeStereo(kSourceMuteCells, kMuteClosed)
        .transform([this] { delay_.waitMs(kSourceMuteSlewMs); });
}

// uses-cert: stamp GOLD 3752-A59C-203B-B9C0
std::expected<void, DspError> SilentSection::reopen()
{
    if (controls_.muteWish() == MuteState::Muted) {
        return {};
    }
    return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
}

/// The failure of the write is the one reported; a second failure here
/// changes nothing, the cells were already closed.
// uses-cert: stamp GOLD CAFB-2819-BB6F-4F2A
void SilentSection::keepMuted()
{
    static_cast<void>(controls_.mute());
}

}  // namespace dsp
