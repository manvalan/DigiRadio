// uses-cert: stamp-file GOLD A33F-FD25-789D-0D2F
/// @file
/// Writes that must not be heard, made under the source mute.

#include "dsp/silent_section.hpp"

#include "dsp/audio_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 12DB-768F-9920-1786
std::expected<void, DspError> SilentSection::close()
{
    return writer_.writeStereo(kSourceMuteCells, kMuteClosed)
        .transform([this] { delay_.waitMs(kSourceMuteSlewMs); });
}

// uses-cert: stamp GOLD 6AA4-16FE-60E2-8129
std::expected<void, DspError> SilentSection::reopen()
{
    if (controls_.muteWish() == MuteState::Muted) {
        return {};
    }
    return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
}

}  // namespace dsp
