// uses-cert: stamp-file GOLD 34E6-353E-F9FE-F2A3
/// @file
/// The analog gate as the other chapters see it.
#include "analog_views/analog_gate_view.hpp"

namespace analog_views {

// uses-cert: stamp GOLD 1C96-17F6-80DE-26CA
bool AnalogGateView::analogOn() const
{
    return gate_.mayUseAnalogPins(clock_.now());
}

// uses-cert: stamp GOLD 7A44-F46E-E566-35AA
core::PowerEpoch AnalogGateView::powerEpoch() const
{
    return gate_.powerEpoch();
}

}  // namespace analog_views
