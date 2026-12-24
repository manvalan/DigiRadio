// uses-cert: stamp-file GOLD 98AD-2583-BE63-7DB2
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

// uses-cert: stamp GOLD D8D0-D1A0-94E9-8534
void FullChargeRule::observe(
    const std::optional<StateOfCharge>& charge) noexcept
{
    if (!charge.has_value()) {
        return;
    }
    const std::int64_t steps = charge->value();
    const bool full = steps >= stepsOf(kChargeStopCharge) ||
        (last_ == LevelVerdict::Full &&
         steps >= stepsOf(kChargeResumeCharge));
    last_ = full ? LevelVerdict::Full : LevelVerdict::Room;
}

// uses-cert: stamp GOLD 627F-D31B-495C-FD1F
LevelVerdict FullChargeRule::verdict() const noexcept
{
    return last_;
}

// uses-cert: stamp GOLD 685B-9480-9ABE-7A7F
core::Ratio<core::percent> shownCharge(StateOfCharge charge) noexcept
{
    const std::int64_t shown = std::int64_t{charge.value()} *
        kFullCharge.value() / stepsOf(kChargeStopCharge);
    return core::Ratio<core::percent>{static_cast<core::percent::Rep>(
        std::min<std::int64_t>(shown, kFullCharge.value()))};
}

}  // namespace power
