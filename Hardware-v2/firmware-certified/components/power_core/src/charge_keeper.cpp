// uses-cert: stamp-file GOLD F371-85D2-CB69-4128
/// @file
/// From the declared battery to the charge enable.
#include "power/charge_keeper.hpp"

namespace power {

// uses-cert: stamp GOLD 2EE2-2BD9-1E73-2295
platform::PlatformStatus ChargeKeeper::tick(
    const std::optional<FaultReading>& faults, core::Instant<core::ms> now)
{
    const platform::PlatformStatus kept = upkeep_.tick(faults, now);
    observe(faults, now);
    const platform::PlatformStatus applied = apply(wantedAt(now));
    return applied.has_value() ? kept : applied;
}

// uses-cert: stamp GOLD 49DA-2D80-7E4E-93A0
void ChargeKeeper::observe(const std::optional<FaultReading>& faults,
                           core::Instant<core::ms> now) noexcept
{
    hold_.observe(chargeFaultPresence(faults), now);
    level_.observe(charge_, now);
}

// uses-cert: stamp GOLD 93D6-4AF5-5F29-9C19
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

// uses-cert: stamp GOLD D8AA-5EAD-99B5-8DB3
void ChargeKeeper::noteTemperature(const DieNote& note) noexcept
{
    temperature_ = note;
}

// uses-cert: stamp GOLD FD1D-50E3-CB93-9254
void ChargeKeeper::noteCharge(
    const std::optional<StateOfCharge>& charge) noexcept
{
    charge_ = charge;
}

// uses-cert: stamp GOLD 98F1-1901-A1F1-AD1B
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

// uses-cert: stamp GOLD AB8F-C038-D6C9-B9BE
const ChargeDecision& ChargeKeeper::decision() const noexcept
{
    return decision_;
}

// uses-cert: stamp GOLD D73F-D324-E255-A50E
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

// uses-cert: stamp GOLD 7999-7BAC-443A-5841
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

// uses-cert: stamp GOLD 1100-B13C-37CA-5ABE
BatteryFitted ChargeKeeper::fitted() const
{
    return parts_.fitment.fitted();
}

}  // namespace power
