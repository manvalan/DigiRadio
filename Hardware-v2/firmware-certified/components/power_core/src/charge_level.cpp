// uses-cert: stamp-file GOLD 6846-77B2-F852-68E5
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
// uses-cert: stamp GOLD 3F66-D87C-D0C4-3C35
std::int64_t stepsOf(core::Ratio<core::percent> charge) noexcept
{
    return std::int64_t{charge.value()} * kSocStepsPerPercent;
}

}  // namespace

// uses-cert: stamp GOLD D5EA-DB23-D35E-89AB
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

// uses-cert: stamp GOLD DEF2-61DE-C2D1-B8EF
LevelVerdict FullChargeRule::wanted(StateOfCharge charge) const noexcept
{
    const std::int64_t steps = charge.value();
    const bool full = steps >= stepsOf(kChargeStopCharge) ||
        (last_ == LevelVerdict::Full &&
         steps >= stepsOf(kChargeResumeCharge));
    return full ? LevelVerdict::Full : LevelVerdict::Room;
}

// uses-cert: stamp GOLD 1947-5338-E791-510D
LevelVerdict FullChargeRule::withoutReading(
    core::Instant<core::ms> now) const noexcept
{
    const bool settled = now < *missingSince_ ||
        now - *missingSince_ >= kChargeLevelSettle;
    return settled ? LevelVerdict::Unknown : last_;
}

// uses-cert: stamp GOLD A00E-F0C7-89CF-F0FA
LevelVerdict FullChargeRule::verdict() const noexcept
{
    return last_;
}

// uses-cert: stamp GOLD 5828-7F74-1DDD-8F3F
std::optional<FullCharge> FullCharge::make(StateOfCharge soc) noexcept
{
    const std::int64_t steps = soc.value();
    if (steps < stepsOf(kFullMarkLowest) ||
        steps > stepsOf(kFullMarkHighest)) {
        return std::nullopt;
    }
    return FullCharge{soc};
}

// uses-cert: stamp GOLD 4662-ADF9-9C07-4EC2
core::Ratio<core::percent> shownCharge(
    StateOfCharge charge, const std::optional<FullCharge>& full) noexcept
{
    const std::int64_t top = full ? std::int64_t{full->soc().value()}
                                  : stepsOf(kChargeStopCharge);
    const std::int64_t shown =
        std::int64_t{charge.value()} * kFullCharge.value() / top;
    return core::Ratio<core::percent>{static_cast<core::percent::Rep>(
        std::min<std::int64_t>(shown, kFullCharge.value()))};
}

}  // namespace power
