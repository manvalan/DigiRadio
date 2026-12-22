// uses-cert: stamp-file GOLD 7D2F-5F1D-04A6-9ADA
/// @file
/// Record of the standby.

#include "compose/standby_ledger.hpp"

namespace compose {

// uses-cert: stamp GOLD 6CE4-C3D2-0325-8D6E
StandbyLedger::StandbyLedger(svc::IStandby& standby,
                             const svc::IAnalogCycle& analog) noexcept
    : standby_(standby), analog_(analog)
{
}

// uses-cert: stamp GOLD EAA4-9AE6-9BDD-D284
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

// uses-cert: stamp GOLD 2A49-E645-1678-B2C8
std::expected<void, svc::SourceError> StandbyLedger::leave()
{
    const std::scoped_lock lock(order_);
    const auto left = standby_.leave();
    if (left) {
        held_ = false;
    }
    return left;
}

// uses-cert: stamp GOLD D593-B2A6-B3DD-2894
bool StandbyLedger::held() const
{
    return held_ && analog_.analogOn() && analog_.powerCycles() == cycle_;
}

}  // namespace compose
