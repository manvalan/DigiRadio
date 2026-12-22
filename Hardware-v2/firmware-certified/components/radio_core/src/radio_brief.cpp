// uses-cert: stamp-file GOLD 9333-6757-F81C-8C6E
/// @file
/// The letter of a health.

#include "radio/radio_brief.hpp"

namespace radio {

// uses-cert: stamp GOLD 01EE-CFCE-8B58-513D
RadioBrief briefOf(const RadioHealth& health) noexcept
{
    if (!health.analog) {
        return RadioBrief::Off;
    }
    if (health.lastError.has_value()) {
        return RadioBrief::Error;
    }
    if (!health.chip.booted) {
        return RadioBrief::Idle;
    }
    return health.chip.band == RadioBand::Fm ? RadioBrief::Fm
                                             : RadioBrief::Dab;
}

}  // namespace radio
