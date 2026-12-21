// uses-cert: stamp-file GOLD 681E-5183-851C-DF8A
/// @file
/// The analog supply of the BT1058, read from the analog gate.

#include "bt1058/gate_analog_view.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 9F61-DB1B-61F2-6E9E
GateAnalogView::GateAnalogView(const platform::AnalogGate& gate) noexcept
    : gate_(gate)
{
}

// uses-cert: stamp GOLD E7AE-EAFE-1A1F-18EA
AnalogState GateAnalogView::analog(std::uint32_t nowMs) const
{
    return gate_.mayUseAnalogPins(nowMs) ? AnalogState::On : AnalogState::Off;
}

}  // namespace bt1058
