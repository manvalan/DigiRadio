// uses-cert: stamp-file GOLD A77A-B9EC-6766-50A0
/// @file
/// State of the analog supply, read from the board power rails.

#include "dsp/rails_analog_power.hpp"

#include <cstdint>

namespace dsp {

// uses-cert: stamp GOLD BF4E-F081-567C-112F
RailsAnalogPower::RailsAnalogPower(const platform::PowerRails& rails,
                                   const IDspClock& clock) noexcept
    : rails_(rails), clock_(clock)
{
}

// uses-cert: stamp GOLD E1DF-72E7-495E-5CAB
bool RailsAnalogPower::analogOn() const
{
    // The rails count 32-bit milliseconds that wrap.
    const auto nowMs = static_cast<std::uint32_t>(
        clock_.now().sinceBoot().count());
    return rails_.analogEnabled() && rails_.settled(nowMs);
}

}  // namespace dsp
