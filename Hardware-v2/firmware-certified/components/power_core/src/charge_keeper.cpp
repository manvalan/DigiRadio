// uses-cert: stamp-file GOLD 2670-BB72-6978-4AA5
/// @file
/// From the declared battery to the charge enable.
#include "power/charge_keeper.hpp"

namespace power {

// uses-cert: stamp GOLD 3509-18C9-B778-D247
platform::PlatformStatus ChargeKeeper::tick(
    const std::optional<FaultReading>& faults, core::Instant<core::ms> now)
{
    const platform::PlatformStatus kept = upkeep_.tick(faults, now);
    observe(faults, now);
    const platform::PlatformStatus applied = apply(wantedAt(now));
    return applied.has_value() ? kept : applied;
}

// uses-cert: stamp GOLD 47D9-0ECD-0B0C-9518
void ChargeKeeper::observe(const std::optional<FaultReading>& faults,
                           core::Instant<core::ms> now) noexcept
{
    hold_.observe(chargeFaultPresence(faults), now);
    level_.observe(charge_, now);
}

// uses-cert: stamp GOLD 72A2-9642-DAB4-672E
ChargeDecision ChargeKeeper::wantedAt(core::Instant<core::ms> now) const
{
    const BatteryFitted battery = fitted();
    return {.state = ChargeState::Unknown,
            .reason = reasonOf(battery, hold_.holdAt(now)),
            .battery = battery,
            .reapplied = upkeep_.reapplied(),
            .temperature = temperature_,
            .chargeLimit = upkeep_.limitRead()};
}

// uses-cert: stamp GOLD 6AC4-8727-ABAA-25AB
void ChargeKeeper::noteTemperature(const DieNote& note) noexcept
{
    temperature_ = note;
}

// uses-cert: stamp GOLD 76A2-7C89-0D96-7918
void ChargeKeeper::noteCharge(
    const std::optional<StateOfCharge>& charge) noexcept
{
    charge_ = charge;
}

// uses-cert: stamp GOLD F39B-6B1C-2FFA-236A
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

// uses-cert: stamp GOLD 23FE-CF95-5D90-26BE
const ChargeDecision& ChargeKeeper::decision() const noexcept
{
    return decision_;
}

// uses-cert: stamp GOLD 74B0-D333-DC66-E209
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

// uses-cert: stamp GOLD 841B-4BB1-C226-152F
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

// uses-cert: stamp GOLD E676-5FD2-85D3-7C83
BatteryFitted ChargeKeeper::fitted() const
{
    return parts_.fitment.fitted();
}

}  // namespace power
