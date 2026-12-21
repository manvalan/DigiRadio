// uses-cert: stamp-file GOLD 5B4B-4876-5105-FFC5
/// @file
/// The analog gate as the other chapters see it.
#include "analog_views/analog_gate_view.hpp"

namespace analog_views {

// uses-cert: stamp GOLD 3FC6-7A23-E09C-BB5C
bool AnalogGateView::analogOn() const
{
    return gate_.mayUseAnalogPins(clock_.nowMs());
}

}  // namespace analog_views
