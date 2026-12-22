// uses-cert: stamp-file GOLD 8025-6017-C33E-5B6F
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

// uses-cert: stamp GOLD 2B95-E050-6B25-34AE
core::PowerEpoch AnalogGateView::powerEpoch() const
{
    return gate_.powerEpoch();
}

}  // namespace analog_views
