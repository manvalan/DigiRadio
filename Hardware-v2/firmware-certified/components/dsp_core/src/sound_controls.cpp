// uses-cert: stamp-file GOLD BAAB-36F8-BFD1-E00D
/// @file
/// Carries out the sound commands on the running program.

#include "dsp/sound_controls.hpp"

#include "dsp/bass_boost.hpp"
#include "dsp/bass_enhancer.hpp"
#include "dsp/compressor.hpp"
#include "dsp/run_change.hpp"
#include "dsp/stereo_image.hpp"

namespace dsp {

// uses-cert: stamp GOLD E4A9-2063-4060-C202
std::expected<void, DspError> SoundControls::run(const SoundCommand& command)
{
    return runChange(probe_, command,
        [this](const auto& wanted) { return apply(wanted); });
}

// uses-cert: stamp GOLD 597D-C143-9295-E43B
std::expected<void, DspError> SoundControls::apply(const SetLoudness& wanted)
{
    return controls_.setLoudness(wanted.mode);
}

// uses-cert: stamp GOLD BA60-7422-9A12-14FA
std::expected<EnhancementLevels, DspError> SoundControls::enhancements() const
{
    return requireRunning(probe_).and_then(
        [this] { return readEnhancements(bus_); });
}

// uses-cert: stamp GOLD 8FBE-DF3E-1EA1-63C4
std::expected<void, DspError> SoundControls::apply(
    const SetBassEnhancer& wanted)
{
    return BassEnhancer{writer_}.set(wanted);
}

// uses-cert: stamp GOLD F846-BFE6-C2CA-A5D4
std::expected<void, DspError> SoundControls::apply(const SetBassBoost& wanted)
{
    return BassBoost{writer_, silent_}.set(wanted.level);
}

// uses-cert: stamp GOLD B353-225D-093B-D13A
std::expected<void, DspError> SoundControls::apply(const SetSpread& wanted)
{
    return StereoImage{writer_}.setSpread(wanted.level);
}

// uses-cert: stamp GOLD B8D8-F8FF-8C98-6FFC
std::expected<void, DspError> SoundControls::apply(const SetMatrix& wanted)
{
    return StereoImage{writer_}.setMatrix(wanted.matrix);
}

// uses-cert: stamp GOLD 6C6E-6C13-2696-A95C
std::expected<void, DspError> SoundControls::apply(
    const LoadCompressor& wanted)
{
    return Compressor{writer_, bus_, silent_}.load(wanted.profile);
}

}  // namespace dsp
