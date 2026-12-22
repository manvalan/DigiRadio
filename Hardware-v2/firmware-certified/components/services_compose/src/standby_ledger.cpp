// uses-cert: stamp-file GOLD 67E6-BD87-D304-5172
/// @file
/// Record of the standby.

#include "compose/standby_ledger.hpp"

namespace compose {

// uses-cert: stamp GOLD DE2D-085D-7E2D-1130
StandbyLedger::StandbyLedger(svc::IStandby& standby,
                             const svc::IAnalogCycle& analog) noexcept
    : standby_(standby), analog_(analog)
{
}

// uses-cert: stamp GOLD 6AB3-F747-D42D-ED1E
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

// uses-cert: stamp GOLD A659-4B43-6D4B-F605
std::expected<void, svc::SourceError> StandbyLedger::leave()
{
    const std::scoped_lock lock(order_);
    const auto left = standby_.leave();
    if (left) {
        held_ = false;
    }
    return left;
}

// uses-cert: stamp GOLD DA3E-0A4C-B808-B55B
bool StandbyLedger::held() const
{
    return held_ && analog_.analogOn() &&
           analog_.powerEpoch() == epoch_.load();
}

}  // namespace compose
