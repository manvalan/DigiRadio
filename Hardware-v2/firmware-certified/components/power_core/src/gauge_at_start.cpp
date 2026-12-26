// uses-cert: stamp-file GOLD 1D71-F148-BD25-8206
/// @file
/// Whether the gauge answered after the boot.

#include "power/gauge_at_start.hpp"

#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 14CF-49B4-B33A-666B
void GaugeAtStart::observe(GaugePresence presence,
                           core::Instant<core::ms> now) noexcept
{
    if (presence == GaugePresence::Present) {
        state_ = GaugeAtStartState::Seen;
        return;
    }
    const bool over = now.fromOrigin() >= kGaugeStartWindow;
    if (over && state_ == GaugeAtStartState::Pending) {
        state_ = GaugeAtStartState::NeverSeen;
    }
}

}  // namespace power
