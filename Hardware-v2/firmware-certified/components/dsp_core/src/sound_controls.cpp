// uses-cert: stamp-file GOLD 0984-7E07-9E69-8163
/// @file
/// Carries out the sound commands on the running program.

#include "dsp/sound_controls.hpp"

#include "dsp/bass_boost.hpp"
#include "dsp/compressor.hpp"
#include "dsp/run_change.hpp"
#include "dsp/stereo_image.hpp"

namespace dsp {

// uses-cert: stamp GOLD 7B15-1F50-849E-AF11
std::expected<void, DspError> SoundControls::run(const SoundCommand& command)
{
    return runChange(probe_, command,
        [this](const auto& wanted) { return apply(wanted); });
}

// uses-cert: stamp GOLD E760-3284-3C6F-8821
std::expected<void, DspError> SoundControls::apply(const SetLoudness& wanted)
{
    return controls_.setLoudness(wanted.mode);
}

// uses-cert: stamp GOLD 26E6-FDB7-C603-E50B
std::expected<EnhancementLevels, DspError> SoundControls::enhancements() const
{
    return requireRunning(probe_).and_then(
        [this] { return readEnhancements(bus_); });
}

// uses-cert: stamp GOLD 515F-766F-EA06-84D9
std::expected<void, DspError> SoundControls::apply(const SetBassBoost& wanted)
{
    return BassBoost{writer_, silent_}.set(wanted.level);
}

// uses-cert: stamp GOLD EC52-473E-46A1-78D5
std::expected<void, DspError> SoundControls::apply(const SetSpread& wanted)
{
    return StereoImage{writer_}.setSpread(wanted.level);
}

// uses-cert: stamp GOLD 3D7F-DFB1-2315-59EA
std::expected<void, DspError> SoundControls::apply(const SetMatrix& wanted)
{
    return StereoImage{writer_}.setMatrix(wanted.matrix);
}

// uses-cert: stamp GOLD EB8D-5367-5A3E-7060
std::expected<void, DspError> SoundControls::apply(
    const LoadCompressor& wanted)
{
    return Compressor{writer_, bus_, silent_}.load(wanted.profile);
}

}  // namespace dsp
