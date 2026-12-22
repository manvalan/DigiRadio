// uses-cert: stamp-file GOLD 92A4-A2F9-1E2B-7240
/// @file
/// The wanted equalizer as part of the DSP start-up.

#include "dsp/sound_restoring_setup.hpp"

namespace dsp {

// uses-cert: stamp GOLD F2F1-FAED-F28C-8B7C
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
