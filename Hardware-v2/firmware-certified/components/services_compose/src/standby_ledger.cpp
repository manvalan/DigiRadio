// uses-cert: stamp-file GOLD 84EA-85C4-20FE-8665
/// @file
/// Record of the standby.

#include "compose/standby_ledger.hpp"

namespace compose {

// uses-cert: stamp GOLD DD66-91F2-6FD1-6005
StandbyLedger::StandbyLedger(svc::IStandby& standby,
                             const svc::IAnalogCycle& analog) noexcept
    : standby_(standby), analog_(analog)
{
}

// uses-cert: stamp GOLD 0758-1A29-C3E2-9F23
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

// uses-cert: stamp GOLD 6E90-9BB5-AEDE-9854
std::expected<void, svc::SourceError> StandbyLedger::leave()
{
    const std::scoped_lock lock(order_);
    const auto left = standby_.leave();
    if (left) {
        held_ = false;
    }
    return left;
}

// uses-cert: stamp GOLD 3AAE-D6F6-24D4-0007
bool StandbyLedger::held() const
{
    return held_ && analog_.analogOn() &&
           analog_.powerEpoch() == epoch_.load();
}

}  // namespace compose
