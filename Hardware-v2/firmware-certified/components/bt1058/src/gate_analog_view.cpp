// uses-cert: stamp-file GOLD 099B-7739-09F4-AFA3
/// @file
/// The analog supply of the BT1058, read from the analog gate.

#include "bt1058/gate_analog_view.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 5330-ADB5-42BC-573B
GateAnalogView::GateAnalogView(const platform::AnalogGate& gate) noexcept
    : gate_(gate)
{
}

// uses-cert: stamp GOLD AB68-808C-6BD4-CBE1
AnalogState GateAnalogView::analog(core::Instant<core::ms> now) const
{
    return gate_.mayUseAnalogPins(now) ? AnalogState::On
                                       : AnalogState::Off;
}

// uses-cert: stamp GOLD A996-31EC-420E-E015
core::PowerEpoch GateAnalogView::powerEpoch() const
{
    return gate_.powerEpoch();
}

}  // namespace bt1058
