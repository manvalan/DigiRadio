// uses-cert: stamp-file GOLD 5E9A-EC5C-164F-4D84
/// @file
/// Carries out the sound commands on the running program.

#include "dsp/sound_controls.hpp"

#include "dsp/run_change.hpp"

namespace dsp {

// uses-cert: stamp GOLD AE76-C205-67EF-C769
std::expected<void, DspError> SoundControls::run(const SoundCommand& command)
{
    return runChange(probe_, command,
        [this](const auto& wanted) { return apply(wanted); });
}

// uses-cert: stamp GOLD 56EB-50FE-7121-D36D
std::expected<void, DspError> SoundControls::apply(const SetLoudness& wanted)
{
    return controls_.setLoudness(wanted.mode);
}

}  // namespace dsp
