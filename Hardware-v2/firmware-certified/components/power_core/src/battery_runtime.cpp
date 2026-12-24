// uses-cert: stamp-file GOLD E69A-8329-DEF2-EC1B
/// @file
/// Time to empty or to full, from the charge and the rate of the gauge.

#include "power/battery_runtime.hpp"

#include <cstdlib>

#include "power/charge_level_constants.hpp"
#include "power/gauge_constants.hpp"

namespace power {

namespace {

/// Which way the time runs for this rate and input; nothing for none.
// uses-cert: stamp GOLD E77D-EB70-D119-481A
std::optional<RuntimeKind> kindOf(
    ChargeRate rate, std::optional<VbusPresence> input) noexcept
{
    if (std::abs(rate.value()) < kRuntimeMinRateSteps) {
        return std::nullopt;
    }
    if (rate.value() < 0 && input == VbusPresence::Absent) {
        return RuntimeKind::ToEmpty;
    }
    if (rate.value() > 0 && input == VbusPresence::Present) {
        return RuntimeKind::ToFull;
    }
    return std::nullopt;
}

/// The charge between the level and the end, in SOC steps; never below 0.
// uses-cert: stamp GOLD 71B4-E74D-6B40-8B3C
std::int64_t stepsLeft(RuntimeKind kind, StateOfCharge charge) noexcept
{
    const std::int64_t end = (kind == RuntimeKind::ToEmpty
                                  ? kCutCharge.value()
                                  : kChargeStopCharge.value()) *
        kSocStepsPerPercent;
    const std::int64_t left = kind == RuntimeKind::ToEmpty
        ? charge.value() - end
        : end - charge.value();
    return left > 0 ? left : 0;
}

}  // namespace

// uses-cert: stamp GOLD F9A7-92AC-BEA9-812A
std::optional<BatteryRuntime> batteryRuntime(
    const BatteryLevel& level, std::optional<VbusPresence> input) noexcept
{
    const auto rate = level.service.rate;
    const auto kind = rate.has_value() ? kindOf(*rate, input) : std::nullopt;
    if (!kind.has_value()) {
        return std::nullopt;
    }
    const std::int64_t perHour = static_cast<std::int64_t>(
        std::abs(rate->value())) * kRateStepMilliPercentPerHour *
        kSocStepsPerPercent;
    const core::Delay<core::s> left{stepsLeft(*kind, level.charge) * kMilli *
                                    kSecondsPerHour / perHour};
    if (left > kRuntimeLongest) {
        return std::nullopt;
    }
    return BatteryRuntime{*kind, left};
}

}  // namespace power
