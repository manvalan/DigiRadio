// uses-cert: stamp-file GOLD 79DB-FD5F-06C4-1228
/// @file
/// The analog gate as the other chapters see it.
#include "analog_views/analog_gate_view.hpp"

namespace analog_views {

// uses-cert: stamp GOLD F1F8-369B-950C-F3E7
bool AnalogGateView::analogOn() const
{
    return gate_.mayUseAnalogPins(clock_.now());
}

// uses-cert: stamp GOLD 73E3-EAB8-1744-6580
core::PowerEpoch AnalogGateView::powerEpoch() const
{
    return gate_.powerEpoch();
}

}  // namespace analog_views
