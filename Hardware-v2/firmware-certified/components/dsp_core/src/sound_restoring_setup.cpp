// uses-cert: stamp-file GOLD 18DC-3102-4665-C603
/// @file
/// The wanted equalizer and input levels as part of the DSP start-up.

#include "dsp/sound_restoring_setup.hpp"

namespace dsp {

// uses-cert: stamp GOLD 1BED-AFE6-F2FE-07BB
std::expected<void, DspError> SoundRestoringSetup::apply()
{
    return first_.apply().and_then(
        [this]() -> std::expected<void, DspError> {
            // A fresh program holds none of the wanted bands.
            features_.invalidate();
            static_cast<void>(features_.reapply());
            return scenes_.restore();
        });
}

}  // namespace dsp
