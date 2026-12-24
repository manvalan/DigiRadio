// uses-cert: stamp-file GOLD 233B-A68B-FF8B-03D4
/// @file
/// Carries out the sound commands on the running program.

#include "dsp/sound_controls.hpp"

#include "dsp/bass_boost.hpp"
#include "dsp/bass_enhancer.hpp"
#include "dsp/compressor.hpp"
#include "dsp/run_change.hpp"
#include "dsp/stereo_image.hpp"

namespace dsp {

// uses-cert: stamp GOLD 2EC7-5DB9-DEA0-2403
std::expected<void, DspError> SoundControls::run(const SoundCommand& command)
{
    return runChange(probe_, command,
        [this](const auto& wanted) { return apply(wanted); });
}

// uses-cert: stamp GOLD CC62-8A71-E94F-E19F
std::expected<void, DspError> SoundControls::apply(const SetLoudness& wanted)
{
    return controls_.setLoudness(wanted.mode);
}

// uses-cert: stamp GOLD 384E-30AB-141A-09E9
std::expected<EnhancementLevels, DspError> SoundControls::enhancements() const
{
    return requireRunning(probe_).and_then(
        [this] { return readEnhancements(bus_); });
}

// uses-cert: stamp GOLD C757-5963-8A64-63B4
std::expected<void, DspError> SoundControls::apply(
    const SetBassEnhancer& wanted)
{
    return BassEnhancer{writer_}.set(wanted);
}

// uses-cert: stamp GOLD 64A9-BF09-78BB-7EFD
std::expected<void, DspError> SoundControls::apply(const SetBassBoost& wanted)
{
    return BassBoost{writer_, silent_}.set(wanted.level);
}

// uses-cert: stamp GOLD AA78-C9B0-7284-069D
std::expected<void, DspError> SoundControls::apply(const SetSpread& wanted)
{
    return StereoImage{writer_}.setSpread(wanted.level);
}

// uses-cert: stamp GOLD 01EC-02E1-1BC5-AEF5
std::expected<void, DspError> SoundControls::apply(const SetMatrix& wanted)
{
    return StereoImage{writer_}.setMatrix(wanted.matrix);
}

// uses-cert: stamp GOLD 0CFA-9C83-2DFC-BF06
std::expected<void, DspError> SoundControls::apply(
    const LoadCompressor& wanted)
{
    return Compressor{writer_, bus_, silent_}.load(wanted.profile);
}

}  // namespace dsp
