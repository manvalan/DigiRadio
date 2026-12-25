// uses-cert: stamp-file GOLD F591-DB77-4D8B-6C43
/// @file
/// The wanted equalizer and input levels as part of the DSP start-up.

#include "dsp/sound_restoring_setup.hpp"

namespace dsp {

// uses-cert: stamp GOLD 99F7-E911-AB4C-30BF
std::expected<void, DspError> SoundRestoringSetup::apply()
{
    return first_.apply().and_then(
        [this]() -> std::expected<void, DspError> {
            // A fresh program holds none of the wanted bands.
            features_.invalidate();
            static_cast<void>(features_.reapply());
            return desk_.restore();
        });
}

}  // namespace dsp
