// uses-cert: stamp-file GOLD 53C9-F4A3-7180-906F
/// @file
/// The analog supply of the BT1058, read from the analog gate.

#include "bt1058/gate_analog_view.hpp"

#include <cstdint>

namespace bt1058 {

// uses-cert: stamp GOLD 5330-ADB5-42BC-573B
GateAnalogView::GateAnalogView(const platform::AnalogGate& gate) noexcept
    : gate_(gate)
{
}

// uses-cert: stamp GOLD 4FF0-ECCB-3A30-F1C3
AnalogState GateAnalogView::analog(core::Instant<core::ms> now) const
{
    // The gate takes a 32-bit millisecond count, which wraps.
    const auto wrappingMs =
        static_cast<std::uint32_t>(now.fromOrigin().value());
    return gate_.mayUseAnalogPins(wrappingMs) ? AnalogState::On
                                              : AnalogState::Off;
}

// uses-cert: stamp GOLD FF04-941A-6A5C-96C0
core::PowerEpoch GateAnalogView::powerEpoch() const
{
    return core::PowerEpoch::ofPowerUps(gate_.powerCycles());
}

}  // namespace bt1058
