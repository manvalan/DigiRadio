// uses-cert: stamp-file GOLD 3495-32A3-3921-3624
/// @file
/// Forwarding of the analog status.

#include "compose/analog_cycle_view.hpp"

namespace compose {

// uses-cert: stamp GOLD 95D2-ECCD-A276-93A8
AnalogCycleView::AnalogCycleView(const svc::IAnalogStatus& status) noexcept
    : status_(status)
{
}

// uses-cert: stamp GOLD 367E-3942-ECAA-EA74
bool AnalogCycleView::analogOn() const { return status_.analogOn(); }

// uses-cert: stamp GOLD 20D7-647C-E19F-E8C1
std::uint32_t AnalogCycleView::powerCycles() const
{
    return status_.powerCycles();
}

}  // namespace compose
