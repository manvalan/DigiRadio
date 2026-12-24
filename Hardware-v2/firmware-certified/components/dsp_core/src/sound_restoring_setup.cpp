// uses-cert: stamp-file GOLD D6F5-1BD7-039B-9249
/// @file
/// The wanted equalizer as part of the DSP start-up.

#include "dsp/sound_restoring_setup.hpp"

namespace dsp {

// uses-cert: stamp GOLD 5687-A209-172E-4CAD
std::expected<void, DspError> SoundRestoringSetup::apply()
{
    return first_.apply().and_then(
        [this]() -> std::expected<void, DspError> {
            // A fresh program holds none of the wanted bands.
            features_.invalidate();
            static_cast<void>(features_.reapply());
            return {};
        });
}

}  // namespace dsp
