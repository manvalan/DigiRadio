// uses-cert: stamp-file GOLD FE96-BCA9-C2F6-98F2
/// @file
/// From the declared battery to the charge enable.
#include "power/charge_keeper.hpp"

namespace power {

// uses-cert: stamp GOLD 395A-1E1A-948A-1E73
platform::PlatformStatus ChargeKeeper::tick(
    const std::optional<FaultReading>& faults, core::Instant<core::ms> now)
{
    const BatteryFitted battery = fitted();
    hold_.observe(chargeFaultPresence(faults), now);
    const ChargeHoldReason faultHold = hold_.holdAt(now);
    return apply({.state = ChargeState::Unknown,
                  .reason = reasonOf(battery, faultHold),
                  .battery = battery});
}

// uses-cert: stamp GOLD C6A5-ACC8-4505-CCCD
const ChargeDecision& ChargeKeeper::decision() const noexcept
{
    return decision_;
}

// uses-cert: stamp GOLD AAF7-064F-5B2C-90F5
ChargeHoldReason ChargeKeeper::reasonOf(
    BatteryFitted battery, ChargeHoldReason faultHold) const
{
    if (parts_.charger.bootIdentity() != BootIdentity::Identified) {
        return ChargeHoldReason::NotIdentified;
    }
    if (parts_.safety.failure().has_value()) {
        return ChargeHoldReason::UnsafeSession;
    }
    return battery == BatteryFitted::Yes ? faultHold
                                         : ChargeHoldReason::NotFitted;
}

// uses-cert: stamp GOLD 5CFB-420B-E855-A0A0
platform::PlatformStatus ChargeKeeper::apply(ChargeDecision wanted)
{
    const bool charge = wanted.reason == ChargeHoldReason::None;
    const platform::PlatformStatus set = parts_.charger.setCharge(
        charge ? ChargeEnable::Enabled : ChargeEnable::Disabled);
    if (set.has_value()) {
        wanted.state = charge ? ChargeState::On : ChargeState::Off;
    }
    decision_ = wanted;
    const auto failed = parts_.safety.failure();
    // The start-up error is the first one and the one reported.
    return failed.has_value() ? std::unexpected(*failed) : set;
}

// uses-cert: stamp GOLD FBC7-68A3-353A-DFD8
BatteryFitted ChargeKeeper::fitted() const
{
    return parts_.fitment.fitted();
}

}  // namespace power
