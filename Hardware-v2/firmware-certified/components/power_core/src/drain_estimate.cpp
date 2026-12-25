// uses-cert: stamp-file GOLD A450-1F3B-19C6-A27A
/// @file
/// Current, power and energy out of the cell, from SOC and CRATE.

#include "power/drain_estimate.hpp"

#include <cstdint>

#include "power/electrical_constants.hpp"
#include "power/gauge_constants.hpp"

namespace power {

namespace {

/// A stretch of consecutive samples, from first to last, on battery.
// uses-cert: stamp GOLD CB14-7C18-638A-EE42
struct BatteryRun {
    /// Place of its oldest sample.
    std::size_t first;
    /// Place of its newest one, the latest of the history.
    std::size_t last;
};

/// Whether the sample has a SOC taken with VBUS known to be away.
// uses-cert: stamp GOLD 1B67-3CC1-A51C-B183
bool drains(const ElectricalSample& sample) noexcept
{
    return sample.flags.has(SampleFlag::Gauge) &&
        sample.flags.has(SampleFlag::VbusRead) &&
        !sample.flags.has(SampleFlag::VbusPresent);
}

/// Whether the sample at this place is one minute after the one before.
// uses-cert: stamp GOLD 329C-033D-1A06-5D95
bool follows(const ElectricalHistory& history, std::size_t place) noexcept
{
    return history.minuteAt(place).value() ==
        history.minuteAt(place - 1).value() + 1;
}

/// The run that ends at the latest sample; nothing when that one does not
/// drain.
// uses-cert: stamp GOLD 026A-07BC-20D3-C987
std::optional<BatteryRun> latestRun(const ElectricalHistory& history) noexcept
{
    if (history.size() == 0 || !drains(history.at(history.size() - 1))) {
        return std::nullopt;
    }
    std::size_t first = history.size() - 1;
    while (first > 0 && follows(history, first) &&
           drains(history.at(first - 1))) {
        --first;
    }
    return BatteryRun{first, history.size() - 1};
}

/// Steps of SOC lost over the run; nothing under the least that counts.
// uses-cert: stamp GOLD 1AC3-06DA-CBA1-710E
std::optional<std::int64_t> fallOf(
    const ElectricalHistory& history, const BatteryRun& run) noexcept
{
    const std::int64_t steps =
        std::int64_t{history.at(run.first).gauge.charge.value()} -
        history.at(run.last).gauge.charge.value();
    if (steps < kWindowMinimumSteps) {
        return std::nullopt;
    }
    return steps;
}

/// Quotient of two positive numbers to the nearest whole one.
// uses-cert: stamp GOLD D725-0D76-9AD1-A328
std::int64_t nearest(std::int64_t value, std::int64_t divisor) noexcept
{
    return (value + divisor / 2) / divisor;
}

/// SOC steps in a full cell.
constexpr std::int64_t kFullSteps =
    kSocStepsPerPercent * kFullCharge.value();

/// Mean cell voltage of the run.
// uses-cert: stamp GOLD 11F5-BA37-FEA8-CC78
std::int64_t meanCellMv(
    const ElectricalHistory& history, const BatteryRun& run) noexcept
{
    std::int64_t sum = 0;
    for (std::size_t at = run.first; at <= run.last; ++at) {
        sum += history.at(at).gauge.cell.get().value();
    }
    return nearest(sum, static_cast<std::int64_t>(run.last - run.first + 1));
}

/// The estimate of a run that fell by these steps in this time.
// uses-cert: stamp GOLD 6716-ED01-FA4D-B158
WindowEstimate estimateOf(
    std::int64_t steps, core::Delay<core::s> span,
    core::Charge<core::mAh> capacity) noexcept
{
    const std::int64_t perStep = capacity.value() * kSecondsPerHour;
    const std::int64_t divisor = kFullSteps * span.value();
    const auto current =
        static_cast<std::int32_t>(nearest(steps * perStep, divisor));
    const auto error = static_cast<std::int32_t>(
        (kSocDifferenceErrorSteps * perStep + divisor - 1) / divisor);
    return {core::Current<core::mA>{current}, core::Current<core::mA>{error},
            core::Power<core::mW>{0}, span};
}

/// Time between the first and the last sample of the run.
// uses-cert: stamp GOLD 8D32-A421-C463-24CE
core::Delay<core::s> spanOf(const BatteryRun& run) noexcept
{
    return kHistoryPeriod *
        static_cast<std::int64_t>(run.last - run.first);
}

/// Power of a current at a voltage.
// uses-cert: stamp GOLD D6D4-6D7A-27D6-2FDF
core::Power<core::mW> powerOf(
    core::Current<core::mA> current, std::int64_t millivolts) noexcept
{
    return core::Power<core::mW>{static_cast<std::int32_t>(
        nearest(current.value() * millivolts, kMilli))};
}

/// Whether VBUS was there one minute before the run began.
// uses-cert: stamp GOLD 943E-0934-1E21-B30E
bool unplugSeen(
    const ElectricalHistory& history, const BatteryRun& run) noexcept
{
    return run.first > 0 && follows(history, run.first) &&
        history.at(run.first - 1).flags.has(SampleFlag::VbusPresent);
}

}  // namespace

// uses-cert: stamp GOLD F35B-EF71-62EA-674F
bool onBattery(const PowerStatus& status) noexcept
{
    return status.reading && status.reading->vbus == VbusPresence::Absent;
}

// uses-cert: stamp GOLD 76AF-602E-3929-F9DD
std::optional<core::Current<core::mA>> rateCurrent(
    const PowerStatus& status, core::Charge<core::mAh> capacity) noexcept
{
    if (!onBattery(status) || !status.level ||
        !status.level->service.rate) {
        return std::nullopt;
    }
    const std::int64_t fall = -std::int64_t{
        status.level->service.rate->value()} * kRateStepMilliPercentPerHour;
    const std::int64_t current = nearest(
        fall * capacity.value(), kMilli * kFullCharge.value());
    if (fall <= 0 || current == 0) {
        return std::nullopt;
    }
    return core::Current<core::mA>{static_cast<std::int32_t>(current)};
}

// uses-cert: stamp GOLD F35A-656B-867B-2CA9
std::optional<WindowEstimate> windowEstimate(
    const ElectricalHistory& history,
    core::Charge<core::mAh> capacity) noexcept
{
    const auto run = latestRun(history);
    if (!run || spanOf(*run) < kWindowMinimum) {
        return std::nullopt;
    }
    const auto steps = fallOf(history, *run);
    if (!steps) {
        return std::nullopt;
    }
    WindowEstimate estimate = estimateOf(*steps, spanOf(*run), capacity);
    if (estimate.current.value() == 0) {
        return std::nullopt;
    }
    estimate.power = powerOf(estimate.current, meanCellMv(history, *run));
    return estimate;
}

// uses-cert: stamp GOLD 13D7-4B44-DF58-9D51
std::optional<core::Energy<core::mWh>> energySinceUnplug(
    const ElectricalHistory& history,
    core::Energy<core::mWh> energy) noexcept
{
    const auto run = latestRun(history);
    if (!run || !unplugSeen(history, *run)) {
        return std::nullopt;
    }
    const auto steps = fallOf(history, *run);
    if (!steps) {
        return std::nullopt;
    }
    return core::Energy<core::mWh>{static_cast<std::int32_t>(
        nearest(*steps * energy.value(), kFullSteps))};
}

// uses-cert: stamp GOLD 37F4-A9A8-477D-E96D
DrainFigures drainOf(
    const PowerStatus& status, const ElectricalHistory& history) noexcept
{
    if (!onBattery(status)) {
        return {};
    }
    return {rateCurrent(status, kCellCapacity),
            windowEstimate(history, kCellCapacity),
            energySinceUnplug(history, kCellEnergy)};
}

}  // namespace power
