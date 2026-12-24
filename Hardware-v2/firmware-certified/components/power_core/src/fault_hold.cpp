// uses-cert: stamp-file GOLD 8FB0-40F3-7E3C-BA59
/// @file
/// The hold of the charge after a fault.
#include "power/fault_hold.hpp"

#include "power/fault_set.hpp"
#include "power/power_constants.hpp"

namespace power {

namespace {

/// Whether the charger stopped for heat or for its safety timer.
// uses-cert: stamp GOLD 3400-B37C-E788-599A
bool stopsCharge(ChargeFault fault) noexcept
{
    return fault == ChargeFault::Thermal ||
        fault == ChargeFault::SafetyTimer;
}

}  // namespace

// uses-cert: stamp GOLD BFFA-3DB2-5062-543F
FaultPresence chargeFaultPresence(
    const std::optional<FaultReading>& faults) noexcept
{
    if (!faults.has_value()) {
        return FaultPresence::Present;
    }
    const FaultSet& now = faults->present;
    const bool raised = stopsCharge(now.charge()) ||
        now.battery() == FaultState::Raised ||
        now.thermistor() == FaultState::Raised ||
        now.watchdog() == FaultState::Raised;
    return raised ? FaultPresence::Present : FaultPresence::Absent;
}

// uses-cert: stamp GOLD E91A-B952-2947-E65E
void FaultHold::observe(
    FaultPresence presence, core::Instant<core::ms> now) noexcept
{
    const FaultPresence before = last_;
    last_ = presence;
    if (presence == FaultPresence::Present) {
        clearedAt_.reset();
    } else if (before == FaultPresence::Present ||
               (clearedAt_.has_value() && now < *clearedAt_)) {
        clearedAt_ = now;
    }
}

// uses-cert: stamp GOLD EA7B-DA47-C7D7-A105
ChargeHoldReason FaultHold::holdAt(core::Instant<core::ms> now) const noexcept
{
    if (last_ == FaultPresence::Present) {
        return ChargeHoldReason::Fault;
    }
    const bool cooling =
        clearedAt_.has_value() && now - *clearedAt_ < kFaultCooling;
    return cooling ? ChargeHoldReason::FaultCooling : ChargeHoldReason::None;
}

}  // namespace power
