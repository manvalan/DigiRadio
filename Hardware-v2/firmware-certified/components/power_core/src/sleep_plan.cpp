// uses-cert: stamp-file GOLD F339-41F7-89A8-C9B6
/// @file
/// The decision of the light sleep.
#include "power/sleep_plan.hpp"

#include "power/sleep_constants.hpp"

namespace power {

namespace {

/// Why the work under way keeps the radio awake, if it does.
// uses-cert: stamp GOLD 5B37-8C01-2E84-BADB
std::optional<SleepRefusal> workRefusal(const SleepFacts& facts) noexcept
{
    if (facts.image != boot::ImageTrust::Confirmed) {
        return SleepRefusal::TrialImage;
    }
    if (facts.ota == storage::OtaActivity::Running) {
        return SleepRefusal::OtaInProgress;
    }
    if (facts.storage == StorageActivity::Writing) {
        return SleepRefusal::StorageBusy;
    }
    return std::nullopt;
}

/// Why the power or an alarm keeps the radio awake, if they do.
// uses-cert: stamp GOLD 674F-7B5E-B965-8CE2
std::optional<SleepRefusal> powerRefusal(const SleepFacts& facts) noexcept
{
    if (facts.battery == BatteryState::Critical) {
        return SleepRefusal::BatteryCritical;
    }
    if (facts.alert == AlertState::Active) {
        return SleepRefusal::AlertStuck;
    }
    if (facts.alarmIn && *facts.alarmIn <= kAlarmWakeLead) {
        return SleepRefusal::AlarmSoon;
    }
    return std::nullopt;
}

/// The timer: the alarm with an external supply, the recheck of the cell
/// on the battery, where an alarm is not waited for.
// uses-cert: stamp GOLD 91F1-54CC-D687-58F7
SleepPlan planFor(const SleepFacts& facts) noexcept
{
    if (facts.supply != ExternalPower::Present) {
        return SleepPlan{kSleepBatteryRecheck};
    }
    if (!facts.alarmIn) {
        return SleepPlan{};
    }
    return SleepPlan{*facts.alarmIn - kAlarmWakeLead};
}

}  // namespace

// uses-cert: stamp GOLD 6B05-2752-DE7C-A2D9
std::expected<SleepPlan, SleepRefusal> planSleep(
    const SleepFacts& facts) noexcept
{
    if (const auto refusal = workRefusal(facts)) {
        return std::unexpected{*refusal};
    }
    if (const auto refusal = powerRefusal(facts)) {
        return std::unexpected{*refusal};
    }
    return planFor(facts);
}

}  // namespace power
