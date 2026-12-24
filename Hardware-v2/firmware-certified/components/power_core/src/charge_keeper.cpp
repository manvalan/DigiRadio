// uses-cert: stamp-file GOLD 7024-4F71-2334-3BB9
/// @file
/// From the declared battery to the charge enable.
#include "power/charge_keeper.hpp"

namespace power {

// uses-cert: stamp GOLD A945-2789-2140-FB20
platform::PlatformStatus ChargeKeeper::tick(
    const std::optional<FaultReading>& faults, core::Instant<core::ms> now)
{
    const platform::PlatformStatus kept = upkeep_.tick(faults, now);
    hold_.observe(chargeFaultPresence(faults), now);
    const platform::PlatformStatus applied = apply(wantedAt(now));
    return applied.has_value() ? kept : applied;
}

// uses-cert: stamp GOLD 7136-14DC-93C6-43A0
ChargeDecision ChargeKeeper::wantedAt(core::Instant<core::ms> now) const
{
    const BatteryFitted battery = fitted();
    return {.state = ChargeState::Unknown,
            .reason = reasonOf(battery, hold_.holdAt(now)),
            .battery = battery,
            .reapplied = upkeep_.reapplied()};
}

// uses-cert: stamp GOLD DB06-5B94-7FFD-2E93
void ChargeKeeper::noteTemperature(TemperatureVerdict verdict) noexcept
{
    temperature_ = verdict;
}

// uses-cert: stamp GOLD 82ED-F7C4-C10D-1501
ChargeHoldReason ChargeKeeper::heldBy(
    ChargeHoldReason faultHold) const noexcept
{
    const bool outOfWindow = temperature_ == TemperatureVerdict::TooCold ||
        temperature_ == TemperatureVerdict::TooHot;
    if (faultHold == ChargeHoldReason::None && outOfWindow) {
        return ChargeHoldReason::Temperature;
    }
    return faultHold;
}

// uses-cert: stamp GOLD 844E-CA41-580F-9840
const ChargeDecision& ChargeKeeper::decision() const noexcept
{
    return decision_;
}

// uses-cert: stamp GOLD F8BB-7430-E8AD-179D
ChargeHoldReason ChargeKeeper::reasonOf(
    BatteryFitted battery, ChargeHoldReason faultHold) const
{
    if (parts_.charger.bootIdentity() != BootIdentity::Identified) {
        return ChargeHoldReason::NotIdentified;
    }
    if (upkeep_.safety().failure().has_value()) {
        return ChargeHoldReason::UnsafeSession;
    }
    return battery == BatteryFitted::Yes ? heldBy(faultHold)
                                         : ChargeHoldReason::NotFitted;
}

// uses-cert: stamp GOLD F780-B9C2-9C85-E113
platform::PlatformStatus ChargeKeeper::apply(ChargeDecision wanted)
{
    const bool charge = wanted.reason == ChargeHoldReason::None;
    const platform::PlatformStatus set = parts_.charger.setCharge(
        charge ? ChargeEnable::Enabled : ChargeEnable::Disabled);
    if (set.has_value()) {
        wanted.state = charge ? ChargeState::On : ChargeState::Off;
    }
    decision_ = wanted;
    const auto failed = upkeep_.safety().failure();
    // The start-up error is the first one and the one reported.
    return failed.has_value() ? std::unexpected(*failed) : set;
}

// uses-cert: stamp GOLD 7259-DCB1-5204-6935
BatteryFitted ChargeKeeper::fitted() const
{
    return parts_.fitment.fitted();
}

}  // namespace power
