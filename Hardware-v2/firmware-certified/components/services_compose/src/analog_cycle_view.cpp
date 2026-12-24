// uses-cert: stamp-file GOLD C9B5-1C4C-E5F4-692C
/// @file
/// Forwarding of the analog status.

#include "compose/analog_cycle_view.hpp"

namespace compose {

// uses-cert: stamp GOLD 67FA-2C33-7856-39FD
AnalogCycleView::AnalogCycleView(const svc::IAnalogStatus& status) noexcept
    : status_(status)
{
}

// uses-cert: stamp GOLD 2BFE-0626-C795-1D52
bool AnalogCycleView::analogOn() const { return status_.analogOn(); }

// uses-cert: stamp GOLD 509D-1CFB-CE81-93EC
core::PowerEpoch AnalogCycleView::powerEpoch() const
{
    return status_.powerEpoch();
}

}  // namespace compose
