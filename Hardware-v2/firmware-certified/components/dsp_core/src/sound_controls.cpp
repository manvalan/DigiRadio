// uses-cert: stamp-file GOLD 62C0-2262-4575-4F57
/// @file
/// Carries out the sound commands on the running program.

#include "dsp/sound_controls.hpp"

#include "dsp/bass_boost.hpp"
#include "dsp/bass_enhancer.hpp"
#include "dsp/run_change.hpp"
#include "dsp/stereo_image.hpp"

namespace dsp {

// uses-cert: stamp GOLD 4921-7F27-9B3C-95AE
std::expected<void, DspError> SoundControls::run(const SoundCommand& command)
{
    return runChange(probe_, command,
        [this](const auto& wanted) { return apply(wanted); });
}

// uses-cert: stamp GOLD 0926-DCBF-C35F-561A
std::expected<void, DspError> SoundControls::apply(const SetLoudness& wanted)
{
    return controls_.setLoudness(wanted.mode);
}

// uses-cert: stamp GOLD C650-5771-5C49-CB4D
std::expected<EnhancementLevels, DspError> SoundControls::enhancements() const
{
    return requireRunning(probe_).and_then(
        [this] { return readEnhancements(bus_); });
}

// uses-cert: stamp GOLD 9EBD-917A-91C4-C2A6
std::expected<void, DspError> SoundControls::apply(
    const SetBassEnhancer& wanted)
{
    return BassEnhancer{writer_}.set(wanted);
}

// uses-cert: stamp GOLD 8F20-3658-AA6A-EB59
std::expected<void, DspError> SoundControls::apply(const SetBassBoost& wanted)
{
    return BassBoost{writer_, silent_}.set(wanted.level);
}

// uses-cert: stamp GOLD B624-853F-7D10-0E1E
std::expected<void, DspError> SoundControls::apply(const SetSpread& wanted)
{
    return StereoImage{writer_}.setSpread(wanted.level);
}

// uses-cert: stamp GOLD 8B6F-A495-51B8-C915
std::expected<void, DspError> SoundControls::apply(const SetMatrix& wanted)
{
    return StereoImage{writer_}.setMatrix(wanted.matrix);
}

}  // namespace dsp
