// uses-cert: stamp-file GOLD 4734-BB6D-3370-9D32
/// @file
/// The wanted equalizer and input levels as part of the DSP start-up.

#include "dsp/sound_restoring_setup.hpp"

namespace dsp {

// uses-cert: stamp GOLD E356-4017-EF1B-C589
std::expected<void, DspError> SoundRestoringSetup::apply()
{
    return first_.apply().and_then(
        [this]() -> std::expected<void, DspError> {
            // A fresh program holds none of the wanted bands.
            features_.invalidate();
            static_cast<void>(features_.reapply());
            static_cast<void>(desk_.restore());
            return {};
        });
}

}  // namespace dsp
