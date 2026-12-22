// uses-cert: stamp-file GOLD 13FA-CFD8-B8FC-59A3
/// @file
/// The analog gate as the other chapters see it.
#include "analog_views/analog_gate_view.hpp"

#include <cstdint>

namespace analog_views {

// uses-cert: stamp GOLD 8709-B30C-5483-683A
bool AnalogGateView::analogOn() const
{
    // The gate counts in 32 bits and compares by difference, so it may wrap.
    const auto uptime = clock_.now().fromOrigin().value();
    return gate_.mayUseAnalogPins(static_cast<std::uint32_t>(uptime));
}

// uses-cert: stamp GOLD 32AB-A4BA-9A6D-DD2B
std::uint32_t AnalogGateView::powerCycles() const
{
    return gate_.powerCycles();
}

// uses-cert: stamp GOLD 15FE-BB9C-D721-3702
core::PowerEpoch AnalogGateView::powerEpoch() const
{
    return core::PowerEpoch::ofPowerUps(gate_.powerCycles());
}

}  // namespace analog_views
