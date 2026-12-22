// uses-cert: stamp-file GOLD 7D2F-5F1D-04A6-9ADA
/// @file
/// Record of the standby.

#include "compose/standby_ledger.hpp"

namespace compose {

// uses-cert: stamp GOLD BC8B-0DDE-B811-3986
StandbyLedger::StandbyLedger(svc::IStandby& standby,
                             const svc::IAnalogCycle& analog) noexcept
    : standby_(standby), analog_(analog)
{
}

// uses-cert: stamp GOLD C554-D0AF-A716-46B2
std::expected<void, svc::SourceError> StandbyLedger::enter()
{
    const std::scoped_lock lock(order_);
    const auto entered = standby_.enter();
    if (entered) {
        cycle_ = analog_.powerCycles();
        held_ = true;
    }
    return entered;
}

// uses-cert: stamp GOLD 5FA8-C9BD-440F-E2C8
std::expected<void, svc::SourceError> StandbyLedger::leave()
{
    const std::scoped_lock lock(order_);
    const auto left = standby_.leave();
    if (left) {
        held_ = false;
    }
    return left;
}

// uses-cert: stamp GOLD D330-5236-34AA-7985
bool StandbyLedger::held() const
{
    return held_ && analog_.analogOn() && analog_.powerCycles() == cycle_;
}

}  // namespace compose
