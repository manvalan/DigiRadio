// uses-cert: stamp-file GOLD 79DB-FD5F-06C4-1228
/// @file
/// The analog gate as the other chapters see it.
#include "analog_views/analog_gate_view.hpp"

namespace analog_views {

// uses-cert: stamp GOLD 96B2-193D-F2AD-E6AC
bool AnalogGateView::analogOn() const
{
    return gate_.mayUseAnalogPins(clock_.now());
}

// uses-cert: stamp GOLD 1548-1495-ED99-E7D2
core::PowerEpoch AnalogGateView::powerEpoch() const
{
    return gate_.powerEpoch();
}

}  // namespace analog_views
