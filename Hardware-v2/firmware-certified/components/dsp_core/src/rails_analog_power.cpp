// uses-cert: stamp-file GOLD 1447-538B-BD84-D39E
/// @file
/// State of the analog supply, read from the board power rails.

#include "dsp/rails_analog_power.hpp"

#include "core/point.hpp"
#include "core/quantity.hpp"

namespace dsp {

// uses-cert: stamp GOLD BF4E-F081-567C-112F
RailsAnalogPower::RailsAnalogPower(const platform::PowerRails& rails,
                                   const IDspClock& clock) noexcept
    : rails_(rails), clock_(clock)
{
}

// uses-cert: stamp GOLD C756-A472-835A-A789
bool RailsAnalogPower::analogOn() const
{
    const core::Instant<core::ms> now{
        core::fromChrono<core::ms>(clock_.now().sinceBoot())};
    return rails_.settled(now);
}

}  // namespace dsp
