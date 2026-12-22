// uses-cert: stamp-file GOLD 1FFC-AAE3-3622-DF50
/// @file
/// The analog supply of the BT1058, read from the analog gate.

#include "bt1058/gate_analog_view.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 957E-F6EE-D9F8-F2A8
GateAnalogView::GateAnalogView(const platform::AnalogGate& gate) noexcept
    : gate_(gate)
{
}

// uses-cert: stamp GOLD 4047-7814-8BF0-747D
AnalogState GateAnalogView::analog(std::uint32_t nowMs) const
{
    return gate_.mayUseAnalogPins(nowMs) ? AnalogState::On : AnalogState::Off;
}

// uses-cert: stamp GOLD 2EBC-CA33-DEDB-ED1A
core::PowerEpoch GateAnalogView::powerEpoch() const
{
    return core::PowerEpoch::ofPowerUps(gate_.powerCycles());
}

}  // namespace bt1058
