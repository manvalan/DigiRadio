// uses-cert: stamp-file GOLD 171A-4F0A-8286-BB60
/// @file
/// State of the analog supply, read from the board power rails.

#include "dsp/rails_analog_power.hpp"

#include "core/point.hpp"
#include "core/quantity.hpp"

namespace dsp {

// uses-cert: stamp GOLD 51B3-49D0-7099-0729
RailsAnalogPower::RailsAnalogPower(const platform::PowerRails& rails,
                                   const IDspClock& clock) noexcept
    : rails_(rails), clock_(clock)
{
}

// uses-cert: stamp GOLD 0A06-9A55-5475-A64E
bool RailsAnalogPower::analogOn() const
{
    const core::Instant<core::ms> now{
        core::fromChrono<core::ms>(clock_.now().sinceBoot())};
    return rails_.settled(now);
}

}  // namespace dsp
