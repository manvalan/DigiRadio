// uses-cert: stamp-file GOLD 6EB5-6DD0-5BBC-9BBE
/// @file
/// The analog side of the board, as the radio asks about it.

#include "radio_shell/rails_radio_analog.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD CE96-57E6-12E3-D5B2
RailsRadioAnalog::RailsRadioAnalog(const platform::AnalogGate& gate,
                                   const boot::IClock& clock) noexcept
    : gate_(gate), clock_(clock)
{
}

// uses-cert: stamp GOLD F0FF-48AB-0F27-CE2B
bool RailsRadioAnalog::analogOn() const
{
    return gate_.mayUseAnalogPins(clock_.nowMs());
}

// uses-cert: stamp GOLD 0786-18D7-77AE-BE7B
std::uint32_t RailsRadioAnalog::powerCycles() const
{
    return gate_.powerCycles();
}

}  // namespace radio_shell
