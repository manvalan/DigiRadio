// uses-cert: stamp-file GOLD C96B-DB21-3B8F-DFF9
/// @file
/// Forwarding of the analog status.

#include "compose/analog_cycle_view.hpp"

namespace compose {

// uses-cert: stamp GOLD 2AF0-DE21-04D8-B8A7
AnalogCycleView::AnalogCycleView(const svc::IAnalogStatus& status) noexcept
    : status_(status)
{
}

// uses-cert: stamp GOLD A7DA-DDB8-749B-2A2A
bool AnalogCycleView::analogOn() const { return status_.analogOn(); }

// uses-cert: stamp GOLD FB6A-78A6-6BB7-73A7
core::PowerEpoch AnalogCycleView::powerEpoch() const
{
    return status_.powerEpoch();
}

}  // namespace compose
