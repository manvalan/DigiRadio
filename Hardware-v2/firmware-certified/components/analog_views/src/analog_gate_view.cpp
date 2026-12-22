// uses-cert: stamp-file GOLD 0524-3289-598D-2933
/// @file
/// The analog gate as the other chapters see it.
#include "analog_views/analog_gate_view.hpp"

#include <cstdint>

namespace analog_views {

// uses-cert: stamp GOLD D5A2-A662-597F-1825
bool AnalogGateView::analogOn() const
{
    // The gate counts in 32 bits and compares by difference, so it may wrap.
    const auto uptime = clock_.now().fromOrigin().value();
    return gate_.mayUseAnalogPins(static_cast<std::uint32_t>(uptime));
}

// uses-cert: stamp GOLD 6697-700F-BC72-CDBF
core::PowerEpoch AnalogGateView::powerCycles() const
{
    return gate_.powerCycles();
}

}  // namespace analog_views
