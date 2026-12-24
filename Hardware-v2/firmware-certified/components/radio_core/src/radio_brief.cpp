// uses-cert: stamp-file GOLD 1DCA-73B5-DED9-9134
/// @file
/// The letter of a health.

#include "radio/radio_brief.hpp"

namespace radio {

// uses-cert: stamp GOLD FAE7-EAF2-C95C-2793
RadioBrief briefOf(const RadioHealth& health) noexcept
{
    if (health.analog != AnalogSupply::On) {
        return RadioBrief::Off;
    }
    if (health.lastError.has_value()) {
        return RadioBrief::Error;
    }
    if (health.chip.run != ChipRun::Booted) {
        return RadioBrief::Idle;
    }
    return health.chip.band == Band::Fm ? RadioBrief::Fm
                                             : RadioBrief::Dab;
}

}  // namespace radio
