// uses-cert: stamp-file GOLD 4B50-F2A8-F187-AA21
/// @file
/// From the declared battery to the charge enable.
#include "power/charge_keeper.hpp"

namespace power {

// uses-cert: stamp GOLD BA8F-270A-4927-24FD
platform::PlatformStatus ChargeKeeper::tick(
    const std::optional<FaultReading>& faults, core::Instant<core::ms> now)
{
    const platform::PlatformStatus kept = upkeep_.tick(faults, now);
    observe(faults, now);
    const platform::PlatformStatus applied = apply(wantedAt(now));
    return applied.has_value() ? kept : applied;
}

// uses-cert: stamp GOLD 8562-FD3E-A1C3-B006
void ChargeKeeper::observe(const std::optional<FaultReading>& faults,
                           core::Instant<core::ms> now) noexcept
{
    hold_.observe(chargeFaultPresence(faults), now);
    level_.observe(charge_, now);
}

// uses-cert: stamp GOLD F9E3-0461-86DB-BCBF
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

// uses-cert: stamp GOLD 5334-3680-318F-0ACF
void ChargeKeeper::noteTemperature(const DieNote& note) noexcept
{
    temperature_ = note;
}

// uses-cert: stamp GOLD D694-558C-E58F-E2C8
void ChargeKeeper::noteCharge(
    const std::optional<StateOfCharge>& charge) noexcept
{
    charge_ = charge;
}

// uses-cert: stamp GOLD 854E-95A4-DE11-FA31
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

// uses-cert: stamp GOLD 9B00-0187-9063-D3E5
const ChargeDecision& ChargeKeeper::decision() const noexcept
{
    return decision_;
}

// uses-cert: stamp GOLD 512E-C45E-0BE3-FDAB
ChargeHoldReason ChargeKeeper::reasonOf(
    BatteryFitted battery, ChargeHoldReason faultHold) const
{
    if (parts_.charger.bootIdentity() != BootIdentity::Identified) {
        return ChargeHoldReason::NotIdentified;
    }
    if (upkeep_.safety().failure().has_value()) {
        return ChargeHoldReason::UnsafeSession;
    }
    if (unmanaged()) {
        return ChargeHoldReason::Unmanaged;
    }
    return battery == BatteryFitted::Yes ? heldBy(faultHold)
                                         : ChargeHoldReason::NotFitted;
}

// uses-cert: stamp GOLD 3AAA-349A-C3AF-F83F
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

// uses-cert: stamp GOLD 01FA-AC2F-7B90-468C
bool ChargeKeeper::unmanaged() const noexcept
{
    return parts_.gauge != nullptr &&
        parts_.gauge->state() == GaugeAtStartState::NeverSeen;
}

// uses-cert: stamp GOLD 0F1B-E463-37F3-9FCA
BatteryFitted ChargeKeeper::fitted() const
{
    return parts_.fitment.fitted();
}

}  // namespace power
