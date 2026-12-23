// uses-cert: stamp-file GOLD 1FDC-8149-0EBB-F605
/// @file
/// The hold of the charge after a fault.
#include "power/fault_hold.hpp"

#include "power/fault_set.hpp"
#include "power/power_constants.hpp"

namespace power {

namespace {

/// Whether the charger stopped for heat or for its safety timer.
// uses-cert: stamp GOLD AB9C-DD1E-0DA9-67E5
bool stopsCharge(ChargeFault fault) noexcept
{
    return fault == ChargeFault::Thermal ||
        fault == ChargeFault::SafetyTimer;
}

}  // namespace

// uses-cert: stamp GOLD F7AC-0546-1042-E4E2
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

// uses-cert: stamp GOLD 8FF6-2486-3006-A61C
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

// uses-cert: stamp GOLD FE79-EB11-9465-DC05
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
