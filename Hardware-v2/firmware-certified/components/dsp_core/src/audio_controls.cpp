// uses-cert: stamp-file GOLD 22E3-40DE-54F9-839D
/// @file
/// Volume, mute and source commands of the DSP program.

#include "dsp/audio_controls.hpp"

#include "dsp/audio_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD A2B2-CCBB-39CD-58AB
std::expected<void, DspError> AudioControls::setVolume(double db)
{
    return requireRunning(runState_)
        .and_then([this] { return readMasterVolume(bus_); })
        .and_then([this, db](const ChannelLevels& from) {
            return ramp_.rampTo(from, db);
        });
}

// uses-cert: stamp GOLD EF9C-6D31-7477-F70B
std::expected<void, DspError> AudioControls::mute()
{
    return requireRunning(runState_).and_then([this] {
        // Remembered even if the write fails: the wish was silence.
        muted_ = true;
        return writer_.writeStereo(kSourceMuteCells, kMuteClosed);
    });
}

// uses-cert: stamp GOLD 5233-04C9-CAEB-983D
std::expected<void, DspError> AudioControls::unmute()
{
    return requireRunning(runState_)
        .and_then([this] {
            return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
        })
        .transform([this] { muted_ = false; });
}

// uses-cert: stamp GOLD BCA7-7A76-85FD-17C1
std::expected<void, DspError> AudioControls::selectSource(SourceIndex source)
{
    return requireRunning(runState_).and_then(
        [this, source] { return switchMuted(source); });
}

// uses-cert: stamp GOLD A9E2-A26C-71AC-29AD
std::expected<void, DspError> AudioControls::switchMuted(SourceIndex source)
{
    const auto switched =
        writer_.writeStereo(kSourceMuteCells, kMuteClosed)
            .and_then([this, source] {
                delay_.waitMs(kSourceMuteSlewMs);
                return writer_.writeWord(kCellSourceSelectIndex,
                                         static_cast<std::int32_t>(source));
            });
    if (!switched || muted_) {
        return switched;
    }
    return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
}

}  // namespace dsp
