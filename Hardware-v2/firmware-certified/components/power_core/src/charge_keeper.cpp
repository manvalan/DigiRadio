// uses-cert: stamp-file GOLD 2C56-B928-97FE-21CE
/// @file
/// From the declared battery to the charge enable.
#include "power/charge_keeper.hpp"

namespace power {

// uses-cert: stamp GOLD 520C-DD6A-FDE6-ABBF
platform::PlatformStatus ChargeKeeper::tick(
    const std::optional<FaultReading>& faults, core::Instant<core::ms> now)
{
    const platform::PlatformStatus kept = upkeep_.tick(faults, now);
    hold_.observe(chargeFaultPresence(faults), now);
    const platform::PlatformStatus applied = apply(wantedAt(now));
    return applied.has_value() ? kept : applied;
}

// uses-cert: stamp GOLD 9E7B-E803-666C-E401
ChargeDecision ChargeKeeper::wantedAt(core::Instant<core::ms> now) const
{
    const BatteryFitted battery = fitted();
    return {.state = ChargeState::Unknown,
            .reason = reasonOf(battery, hold_.holdAt(now)),
            .battery = battery,
            .reapplied = upkeep_.reapplied(),
            .temperature = temperature_};
}

// uses-cert: stamp GOLD 1DC2-14E7-92C4-D719
void ChargeKeeper::noteTemperature(const DieNote& note) noexcept
{
    temperature_ = note;
}

// uses-cert: stamp GOLD 56FE-9BBE-3192-4F6F
void ChargeKeeper::noteCharge(
    const std::optional<StateOfCharge>& charge) noexcept
{
    level_.observe(charge);
}

// uses-cert: stamp GOLD 39A0-0141-9D91-B764
ChargeHoldReason ChargeKeeper::heldBy(
    ChargeHoldReason faultHold) const noexcept
{
    const TemperatureVerdict verdict = temperature_.verdict;
    const bool outOfWindow = verdict == TemperatureVerdict::TooCold ||
        verdict == TemperatureVerdict::TooHot;
    if (faultHold != ChargeHoldReason::None) {
        return faultHold;
    }
    if (outOfWindow) {
        return ChargeHoldReason::Temperature;
    }
    return level_.verdict() == LevelVerdict::Full ? ChargeHoldReason::Full
                                                  : ChargeHoldReason::None;
}

// uses-cert: stamp GOLD 2398-04F9-0877-3403
const ChargeDecision& ChargeKeeper::decision() const noexcept
{
    return decision_;
}

// uses-cert: stamp GOLD 9636-274F-E5D6-21F9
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

// uses-cert: stamp GOLD 9600-7923-D4F4-203C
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

// uses-cert: stamp GOLD 305B-7895-EE2A-5B06
BatteryFitted ChargeKeeper::fitted() const
{
    return parts_.fitment.fitted();
}

}  // namespace power
