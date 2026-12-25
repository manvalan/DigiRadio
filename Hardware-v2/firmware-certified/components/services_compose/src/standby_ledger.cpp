// uses-cert: stamp-file GOLD 84EA-85C4-20FE-8665
/// @file
/// Record of the standby.

#include "compose/standby_ledger.hpp"

namespace compose {

// uses-cert: stamp GOLD 257A-A897-ECA0-4E05
StandbyLedger::StandbyLedger(svc::IStandby& standby,
                             const svc::IAnalogCycle& analog) noexcept
    : standby_(standby), analog_(analog)
{
}

// uses-cert: stamp GOLD 83F7-3454-4EFD-EFD5
std::expected<void, svc::SourceError> StandbyLedger::enter()
{
    const std::scoped_lock lock(order_);
    const auto entered = standby_.enter();
    if (entered) {
        epoch_ = analog_.powerEpoch();
        held_ = true;
    }
    return entered;
}

// uses-cert: stamp GOLD 1168-BC2A-2CDD-5378
std::expected<void, svc::SourceError> StandbyLedger::leave()
{
    const std::scoped_lock lock(order_);
    const auto left = standby_.leave();
    if (left) {
        held_ = false;
    }
    return left;
}

// uses-cert: stamp GOLD 1159-C608-8223-5968
bool StandbyLedger::held() const
{
    return held_ && analog_.analogOn() &&
           analog_.powerEpoch() == epoch_.load();
}

}  // namespace compose
