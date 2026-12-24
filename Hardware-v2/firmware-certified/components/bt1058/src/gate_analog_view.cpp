// uses-cert: stamp-file GOLD 5731-7DCA-9919-9C8B
/// @file
/// The analog supply of the BT1058, read from the analog gate.

#include "bt1058/gate_analog_view.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD CF41-BB8C-DCE1-BF50
GateAnalogView::GateAnalogView(const platform::AnalogGate& gate) noexcept
    : gate_(gate)
{
}

// uses-cert: stamp GOLD DFF2-CF65-A148-B06E
AnalogState GateAnalogView::analog(core::Instant<core::ms> now) const
{
    return gate_.mayUseAnalogPins(now) ? AnalogState::On
                                       : AnalogState::Off;
}

// uses-cert: stamp GOLD 1648-F987-FD4F-89DD
core::PowerEpoch GateAnalogView::powerEpoch() const
{
    return gate_.powerEpoch();
}

}  // namespace bt1058
