// uses-cert: stamp-file GOLD 79DB-FD5F-06C4-1228
/// @file
/// The analog gate as the other chapters see it.
#include "analog_views/analog_gate_view.hpp"

namespace analog_views {

// uses-cert: stamp GOLD D00A-F4CC-BF41-82B7
bool AnalogGateView::analogOn() const
{
    return gate_.mayUseAnalogPins(clock_.now());
}

// uses-cert: stamp GOLD 2B95-E050-6B25-34AE
core::PowerEpoch AnalogGateView::powerEpoch() const
{
    return gate_.powerEpoch();
}

}  // namespace analog_views
