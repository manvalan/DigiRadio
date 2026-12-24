// uses-cert: stamp-file GOLD 878E-6673-78AD-BEAE
/// @file
/// The level rule of the charge and the charge the app shows.

#include "power/charge_level.hpp"

#include <algorithm>
#include <cstdint>

#include "power/charge_level_constants.hpp"
#include "power/gauge_constants.hpp"

namespace power {

namespace {

/// A charge in percent, in SOC steps.
// uses-cert: stamp GOLD 23BE-CFA7-48A5-C447
std::int64_t stepsOf(core::Ratio<core::percent> charge) noexcept
{
    return std::int64_t{charge.value()} * kSocStepsPerPercent;
}

}  // namespace

// uses-cert: stamp GOLD A769-82FA-DE51-67E9
void FullChargeRule::observe(const std::optional<StateOfCharge>& charge,
                             core::Instant<core::ms> now) noexcept
{
    if (charge.has_value()) {
        missingSince_.reset();
        last_ = wanted(*charge);
        return;
    }
    if (!missingSince_.has_value()) {
        missingSince_ = now;
    }
    last_ = withoutReading(now);
}

// uses-cert: stamp GOLD 349A-808B-148E-0410
LevelVerdict FullChargeRule::wanted(StateOfCharge charge) const noexcept
{
    const std::int64_t steps = charge.value();
    const bool full = steps >= stepsOf(kChargeStopCharge) ||
        (last_ == LevelVerdict::Full &&
         steps >= stepsOf(kChargeResumeCharge));
    return full ? LevelVerdict::Full : LevelVerdict::Room;
}

// uses-cert: stamp GOLD EF9A-DF7C-73FE-AF3F
LevelVerdict FullChargeRule::withoutReading(
    core::Instant<core::ms> now) const noexcept
{
    const bool settled = now < *missingSince_ ||
        now - *missingSince_ >= kChargeLevelSettle;
    return settled ? LevelVerdict::Unknown : last_;
}

// uses-cert: stamp GOLD D295-9A3C-E246-0638
LevelVerdict FullChargeRule::verdict() const noexcept
{
    return last_;
}

// uses-cert: stamp GOLD BB32-5DC2-A9F3-F612
core::Ratio<core::percent> shownCharge(StateOfCharge charge) noexcept
{
    const std::int64_t shown = std::int64_t{charge.value()} *
        kFullCharge.value() / stepsOf(kChargeStopCharge);
    return core::Ratio<core::percent>{static_cast<core::percent::Rep>(
        std::min<std::int64_t>(shown, kFullCharge.value()))};
}

}  // namespace power
