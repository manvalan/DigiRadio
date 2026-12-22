// uses-cert: stamp-file GOLD C34C-7C22-FD2E-3D98
/// @file
/// Carries out the sound commands on the running program.

#include "dsp/sound_controls.hpp"

#include "dsp/bass_boost.hpp"
#include "dsp/bass_enhancer.hpp"
#include "dsp/run_change.hpp"
#include "dsp/stereo_image.hpp"

namespace dsp {

// uses-cert: stamp GOLD 54A5-022E-A043-0838
std::expected<void, DspError> SoundControls::run(const SoundCommand& command)
{
    return runChange(probe_, command,
        [this](const auto& wanted) { return apply(wanted); });
}

// uses-cert: stamp GOLD 1DD7-78DA-0FE7-7A7E
std::expected<void, DspError> SoundControls::apply(const SetLoudness& wanted)
{
    return controls_.setLoudness(wanted.mode);
}

// uses-cert: stamp GOLD 3029-BFB6-6025-DFDB
std::expected<EnhancementLevels, DspError> SoundControls::enhancements() const
{
    return requireRunning(probe_).and_then(
        [this] { return readEnhancements(bus_); });
}

// uses-cert: stamp GOLD 9D83-0B22-D540-9DFB
std::expected<void, DspError> SoundControls::apply(
    const SetBassEnhancer& wanted)
{
    return BassEnhancer{writer_}.set(wanted);
}

// uses-cert: stamp GOLD EBCA-C134-DEFB-3A66
std::expected<void, DspError> SoundControls::apply(const SetBassBoost& wanted)
{
    return BassBoost{writer_, silent_}.set(wanted.level);
}

// uses-cert: stamp GOLD 2D8C-4B84-E8B2-3280
std::expected<void, DspError> SoundControls::apply(const SetSpread& wanted)
{
    return StereoImage{writer_}.setSpread(wanted.level);
}

}  // namespace dsp
