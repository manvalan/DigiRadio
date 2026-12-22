// uses-cert: stamp-file GOLD 595C-E0BB-6876-9831
/// @file
/// The letter of a health.

#include "radio/radio_brief.hpp"

namespace radio {

// uses-cert: stamp GOLD D798-2FCD-D7D2-39A8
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
