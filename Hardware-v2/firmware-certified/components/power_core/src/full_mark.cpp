// uses-cert: stamp-file GOLD 4B51-C384-DF22-4BFA
/// @file
/// Records the full charge at the end of each charge of the charger.
#include "power/full_mark.hpp"

namespace power {

namespace {

/// Whether VBUS_STAT names an input that can charge.
// uses-cert: stamp GOLD 2D6C-3252-1522-1835
bool inputPresent(InputSource source) noexcept
{
    return source != InputSource::None && source != InputSource::Otg;
}

}  // namespace

// uses-cert: stamp GOLD EF36-CA5B-07C3-5B4C
void FullMark::begin()
{
    full_ = store_.load();
}

// uses-cert: stamp GOLD 9B9F-28AA-F816-2648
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

// uses-cert: stamp GOLD 2DC2-3857-9C38-88FF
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
