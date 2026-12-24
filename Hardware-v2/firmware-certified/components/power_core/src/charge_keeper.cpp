// uses-cert: stamp-file GOLD 6CA8-E110-F872-3CD6
/// @file
/// From the declared battery to the charge enable.
#include "power/charge_keeper.hpp"

namespace power {

// uses-cert: stamp GOLD 4CF0-8658-99F6-CF94
platform::PlatformStatus ChargeKeeper::tick(
    const std::optional<FaultReading>& faults, core::Instant<core::ms> now)
{
    const platform::PlatformStatus kept = upkeep_.tick(faults, now);
    hold_.observe(chargeFaultPresence(faults), now);
    const platform::PlatformStatus applied = apply(wantedAt(now));
    return applied.has_value() ? kept : applied;
}

// uses-cert: stamp GOLD 2DC3-942B-D4C2-60AB
ChargeDecision ChargeKeeper::wantedAt(core::Instant<core::ms> now) const
{
    const BatteryFitted battery = fitted();
    return {.state = ChargeState::Unknown,
            .reason = reasonOf(battery, hold_.holdAt(now)),
            .battery = battery,
            .reapplied = upkeep_.reapplied(),
            .temperature = temperature_};
}

// uses-cert: stamp GOLD 27A5-1399-8948-EAB9
void ChargeKeeper::noteTemperature(const DieNote& note) noexcept
{
    temperature_ = note;
}

// uses-cert: stamp GOLD 3FD5-5839-C3CF-64FE
ChargeHoldReason ChargeKeeper::heldBy(
    ChargeHoldReason faultHold) const noexcept
{
    const TemperatureVerdict verdict = temperature_.verdict;
    const bool outOfWindow = verdict == TemperatureVerdict::TooCold ||
        verdict == TemperatureVerdict::TooHot;
    if (faultHold == ChargeHoldReason::None && outOfWindow) {
        return ChargeHoldReason::Temperature;
    }
    return faultHold;
}

// uses-cert: stamp GOLD 751F-6302-E4EB-25B0
const ChargeDecision& ChargeKeeper::decision() const noexcept
{
    return decision_;
}

// uses-cert: stamp GOLD 0E7F-AC59-6538-B42B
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

// uses-cert: stamp GOLD 1586-2292-DD01-DA29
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

// uses-cert: stamp GOLD C006-53AC-3962-67BB
BatteryFitted ChargeKeeper::fitted() const
{
    return parts_.fitment.fitted();
}

}  // namespace power
