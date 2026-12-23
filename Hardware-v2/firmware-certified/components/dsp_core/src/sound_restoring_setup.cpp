// uses-cert: stamp-file GOLD 9EA2-76BC-0472-CCF6
/// @file
/// The wanted sound as part of the DSP start-up.

#include "dsp/sound_restoring_setup.hpp"

namespace dsp {

// uses-cert: stamp GOLD 60F5-1EE5-C282-7CA4
std::expected<void, DspError> SoundRestoringSetup::apply()
{
    return first_.apply().and_then(
        [this]() -> std::expected<void, DspError> {
            // A fresh program holds none of the wanted sound.
            features_.invalidate();
            static_cast<void>(features_.reapply());
            enhancements_.invalidate();
            static_cast<void>(enhancements_.reapply());
            return {};
        });
}

}  // namespace dsp
