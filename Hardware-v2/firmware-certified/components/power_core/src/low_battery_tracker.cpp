// uses-cert: stamp-file GOLD A203-6EA3-1C02-0728
/// @file
/// Debounce and hysteresis of the low battery.
#include "power/low_battery_tracker.hpp"

#include "power/max17048_registers.hpp"

namespace power {

namespace {

using Instant = core::Instant<core::ms>;

/// The start of an unbroken crossing: the old one, or now.
// uses-cert: stamp GOLD 8E99-A8FE-B6A8-1226
std::optional<Instant> startOf(
    const std::optional<Instant>& since, Instant now) noexcept
{
    return since.value_or(now);
}

/// Whether the sample crosses a threshold of the warning.
// uses-cert: stamp GOLD 3E23-2E03-8C93-8E70
bool isLow(const BatterySample& sample) noexcept
{
    return sample.charge <= kWarnCharge || sample.cell < kWarnCell;
}

/// Whether the sample crosses a threshold of the cut.
// uses-cert: stamp GOLD 0717-D06B-CCB1-136F
bool isCritical(const BatterySample& sample) noexcept
{
    return sample.cell < kCutCell || sample.charge <= kCutCharge;
}

/// Whether the crossing has lasted long enough to count.
// uses-cert: stamp GOLD B539-7CB3-EDD7-87E4
bool lasted(const std::optional<Instant>& since, Instant now) noexcept
{
    return since.has_value() && now - *since >= kBatteryHold;
}

/// VBUS_GD of the round, or nothing.
// uses-cert: stamp GOLD 8895-B62D-D117-3B26
std::optional<VbusPresence> inputOf(const PowerStatus& status) noexcept
{
    if (!status.reading.has_value()) {
        return std::nullopt;
    }
    return status.reading->vbus;
}

/// The level of the gauge as a sample, in whole percent.
// uses-cert: stamp GOLD 3BAD-3DD7-FCA5-10D8
BatterySample sampleOf(const BatteryLevel& level) noexcept
{
    return BatterySample{
        core::Ratio<core::percent>{
            level.charge.value() >> kGaugeHighByteShift},
        level.voltage};
}

}  // namespace

// uses-cert: stamp GOLD 5768-327F-328D-637C
void LowBatteryTracker::observe(
    const BatterySample& sample, Instant now) noexcept
{
    warnSince_ = isLow(sample) ? startOf(warnSince_, now) : std::nullopt;
    cutSince_ =
        isCritical(sample) ? startOf(cutSince_, now) : std::nullopt;
    level_ = levelAfter(sample, now);
}

// uses-cert: stamp GOLD 10BD-32CE-27B7-3E9E
BatteryState LowBatteryTracker::level() const noexcept
{
    return level_;
}

// uses-cert: stamp GOLD 7949-C8C3-D869-1854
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

// uses-cert: stamp GOLD CD41-A175-4ECA-D307
void LowBatteryTracker::interrupt() noexcept
{
    warnSince_.reset();
    cutSince_.reset();
}

// uses-cert: stamp GOLD 292F-5ED5-12A5-3519
void LowBatteryTracker::reset() noexcept
{
    warnSince_.reset();
    cutSince_.reset();
    level_ = BatteryState::Normal;
}

// uses-cert: stamp GOLD B06C-A41D-BBE8-1F7C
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
