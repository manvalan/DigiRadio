// uses-cert: stamp-file GOLD 30B6-8FDE-2E57-6C04
/// @file
/// Records the full charge at the end of each charge of the charger.
#include "power/full_mark.hpp"

namespace power {

namespace {

/// Whether VBUS_STAT names an input that can charge.
// uses-cert: stamp GOLD BB04-5930-4EDD-D787
bool inputPresent(InputSource source) noexcept
{
    return source != InputSource::None && source != InputSource::Otg;
}

}  // namespace

// uses-cert: stamp GOLD 23D8-6C12-E7EE-1132
void FullMark::begin()
{
    full_ = store_.load();
}

// uses-cert: stamp GOLD C0AE-7E4E-9486-8158
void FullMark::observe(const FullMarkInputs& inputs)
{
    const bool ended = inputs.status.phase == ChargePhase::Done &&
        last_ != ChargePhase::Done;
    last_ = inputs.status.phase;
    if (ended && inputs.charge == ChargeState::On &&
        inputPresent(inputs.status.source) && inputs.freshCharge) {
        record(*inputs.freshCharge);
    }
}

// uses-cert: stamp GOLD C067-6B5A-3CD7-5A4A
void FullMark::record(StateOfCharge charge)
{
    const auto full = FullCharge::make(charge);
    if (!full || full == full_) {
        return;
    }
    // A write that failed leaves the old value, so the next one tries again.
    if (store_.save(*full).has_value()) {
        full_ = full;
    }
}

}  // namespace power
