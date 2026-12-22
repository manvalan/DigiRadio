// uses-cert: stamp-file GOLD 1110-8196-AD19-36F7
/// @file
/// The bass enhancer (Super Bass) of the program.

#include "dsp/bass_enhancer.hpp"

#include "dsp/sound_constants.hpp"
#include "dsp/word_mix.hpp"

namespace dsp {

// uses-cert: stamp GOLD 9F77-2E35-0F54-87BF
std::expected<void, DspError> BassEnhancer::set(const SetBassEnhancer& wanted)
{
    const ParamWord intensity = scaledWord(ParamWord{0},
        kShippedBassEnhancerIntensity, wanted.intensity.percent());
    const ParamWord onOff = wanted.mode == BassEnhancerMode::On
        ? kBassEnhancerRunning
        : kBassEnhancerBypassed;
    return writer_
        .writeWord(addressOf(kCellBassEnhancerIntensity), intensity.value())
        .and_then([this, onOff] {
            return writer_.writeWord(
                addressOf(kCellBassEnhancerSwitch), onOff.value());
        });
}

}  // namespace dsp
