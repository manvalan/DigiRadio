// uses-cert: stamp-file GOLD BA00-6484-02B8-3DB0
/// @file
/// State of the analog supply, read from the board power rails.

#include "dsp/rails_analog_power.hpp"

namespace dsp {

// uses-cert: stamp GOLD BF4E-F081-567C-112F
RailsAnalogPower::RailsAnalogPower(const platform::PowerRails& rails,
                                   const IDspClock& clock) noexcept
    : rails_(rails), clock_(clock)
{
}

// uses-cert: stamp GOLD 69F4-1C5F-AD4F-CD25
bool RailsAnalogPower::analogOn() const
{
    return rails_.analogEnabled() && rails_.settled(clock_.nowMs());
}

}  // namespace dsp
