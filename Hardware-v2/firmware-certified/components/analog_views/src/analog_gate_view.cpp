// uses-cert: stamp-file GOLD FD7D-4DC3-33EF-D8CA
/// @file
/// The analog gate as the other chapters see it.
#include "analog_views/analog_gate_view.hpp"

#include <cstdint>

namespace analog_views {

// uses-cert: stamp GOLD 42CE-85AA-2F1D-36E9
bool AnalogGateView::analogOn() const
{
    // The gate counts in 32 bits and compares by difference, so it may wrap.
    const auto uptime = clock_.now().fromOrigin().value();
    return gate_.mayUseAnalogPins(static_cast<std::uint32_t>(uptime));
}

// uses-cert: stamp GOLD 77F0-E959-AD86-23A3
std::uint32_t AnalogGateView::powerCycles() const
{
    return gate_.powerCycles();
}

}  // namespace analog_views
