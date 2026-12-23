// uses-cert: stamp-file GOLD 7B14-503D-BB25-7047
/// @file
/// Carries out the sound commands on the running program.

#include "dsp/sound_controls.hpp"

#include "dsp/bass_enhancer.hpp"
#include "dsp/compressor.hpp"
#include "dsp/run_change.hpp"
#include "dsp/stereo_image.hpp"

namespace dsp {

// uses-cert: stamp GOLD 192A-F7D0-D880-4616
std::expected<void, DspError> SoundControls::run(const SoundCommand& command)
{
    return runChange(probe_, command,
        [this](const auto& wanted) { return apply(wanted); });
}

// uses-cert: stamp GOLD CA8C-1FD7-66A1-A091
std::expected<void, DspError> SoundControls::apply(const SetLoudness& wanted)
{
    return controls_.setLoudness(wanted.mode);
}

// uses-cert: stamp GOLD 21E4-7FC1-D13B-FF02
std::expected<EnhancementLevels, DspError> SoundControls::enhancements() const
{
    return requireRunning(probe_).and_then(
        [this] { return readEnhancements(bus_); });
}

// uses-cert: stamp GOLD 9BBE-F5ED-60AF-A829
std::expected<void, DspError> SoundControls::apply(
    const SetBassEnhancer& wanted)
{
    return BassEnhancer{writer_}.set(wanted);
}

// uses-cert: stamp GOLD D08B-E28C-EACF-C4FC
std::expected<void, DspError> SoundControls::apply(const SetBassBoost& wanted)
{
    return enhancements_.change(EnhanceTarget::BassBoost, wanted.level);
}

// uses-cert: stamp GOLD 8B82-A279-DCF2-4486
std::expected<void, DspError> SoundControls::apply(const SetSpread& wanted)
{
    return enhancements_.change(EnhanceTarget::Spread, wanted.level);
}

// uses-cert: stamp GOLD 47AB-E038-A283-114E
std::expected<void, DspError> SoundControls::apply(const SetMatrix& wanted)
{
    return StereoImage{writer_}.setMatrix(wanted.matrix);
}

// uses-cert: stamp GOLD 4A9F-9B7B-5019-E876
std::expected<void, DspError> SoundControls::apply(
    const LoadCompressor& wanted)
{
    return Compressor{writer_, bus_, silent_}.load(wanted.profile);
}

}  // namespace dsp
