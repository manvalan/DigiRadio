// uses-cert: stamp-file GOLD 55B1-ADF5-984E-6278
/// @file
/// The analog gate as the other chapters see it.
#include "analog_views/analog_gate_view.hpp"

#include <cstdint>

namespace analog_views {

// uses-cert: stamp GOLD 317C-DE42-CB9D-2562
bool AnalogGateView::analogOn() const
{
    // The gate counts in 32 bits and compares by difference, so it may wrap.
    const auto uptime = clock_.now().fromOrigin().value();
    return gate_.mayUseAnalogPins(static_cast<std::uint32_t>(uptime));
}

// uses-cert: stamp GOLD BBF3-A0CF-F9A7-0F46
core::PowerEpoch AnalogGateView::powerEpoch() const
{
    return core::PowerEpoch::ofPowerUps(gate_.powerCycles());
}

}  // namespace analog_views
