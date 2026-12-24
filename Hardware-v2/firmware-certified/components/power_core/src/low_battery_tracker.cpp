// uses-cert: stamp-file GOLD 8495-0B34-95B6-4D88
/// @file
/// Debounce and hysteresis of the low battery.
#include "power/low_battery_tracker.hpp"

#include "power/max17048_registers.hpp"

namespace power {

namespace {

using Instant = core::Instant<core::ms>;

/// The start of an unbroken crossing: the old one, or now.
// uses-cert: stamp GOLD 2CEA-9347-9AC3-0CA2
std::optional<Instant> startOf(
    const std::optional<Instant>& since, Instant now) noexcept
{
    return since.value_or(now);
}

/// Whether the sample crosses a threshold of the warning.
// uses-cert: stamp GOLD 7110-CA13-07BC-3F89
bool isLow(const BatterySample& sample) noexcept
{
    return sample.charge <= kWarnCharge || sample.cell < kWarnCell;
}

/// Whether the sample crosses a threshold of the cut.
// uses-cert: stamp GOLD 3AF3-0966-AB64-9F73
bool isCritical(const BatterySample& sample) noexcept
{
    return sample.cell < kCutCell || sample.charge <= kCutCharge;
}

/// Whether the crossing has lasted long enough to count.
// uses-cert: stamp GOLD CF92-073A-3EDD-A0EB
bool lasted(const std::optional<Instant>& since, Instant now) noexcept
{
    return since.has_value() && now - *since >= kBatteryHold;
}

/// VBUS_GD of the round, or nothing.
// uses-cert: stamp GOLD 531B-B9D8-C500-C96A
std::optional<VbusPresence> inputOf(const PowerStatus& status) noexcept
{
    if (!status.reading.has_value()) {
        return std::nullopt;
    }
    return status.reading->vbus;
}

/// The level of the gauge as a sample, in whole percent.
// uses-cert: stamp GOLD B62B-48E1-00F2-D9FC
BatterySample sampleOf(const BatteryLevel& level) noexcept
{
    return BatterySample{
        core::Ratio<core::percent>{
            level.charge.value() >> kGaugeHighByteShift},
        level.voltage};
}

}  // namespace

// uses-cert: stamp GOLD 5A04-2E04-1E68-4B87
void LowBatteryTracker::observe(
    const BatterySample& sample, Instant now) noexcept
{
    warnSince_ = isLow(sample) ? startOf(warnSince_, now) : std::nullopt;
    cutSince_ =
        isCritical(sample) ? startOf(cutSince_, now) : std::nullopt;
    level_ = levelAfter(sample, now);
}

// uses-cert: stamp GOLD CCF4-ED92-6C70-8070
BatteryState LowBatteryTracker::level() const noexcept
{
    return level_;
}

// uses-cert: stamp GOLD 6F1B-F8B5-5ED3-8ADA
BatteryState LowBatteryTracker::levelAfter(
    const BatterySample& sample, Instant now) const noexcept
{
    if (lasted(cutSince_, now)) {
        return BatteryState::Critical;
    }
    if (lasted(warnSince_, now) && level_ == BatteryState::Normal) {
        return BatteryState::Low;
    }
    const bool cleared =
        sample.charge > kClearCharge && sample.cell >= kClearCell;
    return cleared ? BatteryState::Normal : level_;
}

// uses-cert: stamp GOLD 17AE-A675-4B95-3CCA
void LowBatteryTracker::interrupt() noexcept
{
    warnSince_.reset();
    cutSince_.reset();
}

// uses-cert: stamp GOLD 7CC2-BBD7-51BC-6505
void LowBatteryTracker::reset() noexcept
{
    warnSince_.reset();
    cutSince_.reset();
    level_ = BatteryState::Normal;
}

// uses-cert: stamp GOLD B21F-650E-D2EC-586B
BatteryState BatteryWatch::observe(
    const PowerStatus& status, Instant now) noexcept
{
    const std::optional<VbusPresence> input = inputOf(status);
    if (input == VbusPresence::Present) {
        tracker_.reset();
    }
    if (!input.has_value() || !status.level.has_value()) {
        tracker_.interrupt();
        return BatteryState::Unknown;
    }
    if (*input == VbusPresence::Present) {
        return BatteryState::Normal;
    }
    tracker_.observe(sampleOf(*status.level), now);
    return tracker_.level();
}

}  // namespace power
