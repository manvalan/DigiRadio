// uses-cert: stamp-file GOLD 2A8F-21D0-5CAE-82F1
/// @file
/// Forwarding of the analog status.

#include "compose/analog_cycle_view.hpp"

namespace compose {

// uses-cert: stamp GOLD 81A4-BB96-5EC0-7DCF
AnalogCycleView::AnalogCycleView(const svc::IAnalogStatus& status) noexcept
    : status_(status)
{
}

// uses-cert: stamp GOLD B872-391E-B7FA-C36E
bool AnalogCycleView::analogOn() const { return status_.analogOn(); }

// uses-cert: stamp GOLD 644A-8478-EE11-F18B
core::PowerEpoch AnalogCycleView::powerCycles() const
{
    return status_.powerCycles();
}

}  // namespace compose
