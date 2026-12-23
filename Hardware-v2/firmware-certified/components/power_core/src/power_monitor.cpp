// uses-cert: stamp-file GOLD 0E00-8961-8CE3-227E
/// @file
/// Collection of the power status.
#include "power/power_monitor.hpp"

#include "power/power_constants.hpp"

namespace power {

namespace {

/// The faults of a reading; nothing when the charger was not read.
// uses-cert: stamp GOLD C08F-F842-6173-DDFA
std::optional<FaultReading> faultsOf(
    const platform::PlatformResult<ChargerStatus>& report) noexcept
{
    if (!report.has_value()) {
        return std::nullopt;
    }
    return report->faults;
}

/// The reading of the monitor clock as an instant.
// uses-cert: stamp GOLD 2209-5332-E0C5-B79F
core::Instant<core::ms> instantOf(std::uint32_t nowMs) noexcept
{
    return core::Instant<core::ms>{core::Delay<core::ms>{nowMs}};
}

}  // namespace

// uses-cert: stamp GOLD 63B4-7256-40B3-E419
platform::PlatformStatus PowerMonitor::poll(std::uint32_t nowMs)
{
    alert_.sample(nowMs);
    status_.alert = alert_.state();
    if (due(nowMs)) {
        round_.atMs = nowMs;
        round_.outcome = readChips(nowMs);
    }
    return round_.outcome;
}

// uses-cert: stamp GOLD 0536-2F52-5807-5009
void PowerMonitor::observe(const PowerObservers& observers) noexcept
{
    observers_ = observers;
}

// uses-cert: stamp GOLD FF2F-2984-B97C-5D4A
const PowerStatus& PowerMonitor::last() const noexcept
{
    return status_;
}

// uses-cert: stamp GOLD 322E-34A2-1D9C-2258
bool PowerMonitor::due(std::uint32_t nowMs) const noexcept
{
    return !round_.atMs.has_value() ||
        nowMs - *round_.atMs >= kPowerPoll.value();
}

// uses-cert: stamp GOLD 9E0F-DDA8-8995-ACF5
platform::PlatformStatus PowerMonitor::readChips(std::uint32_t nowMs)
{
    const platform::PlatformStatus charger = chargeRound(nowMs);
    const platform::PlatformStatus gauge = readGauge(nowMs);
    return charger.has_value() ? gauge : charger;
}

// uses-cert: stamp GOLD BCDE-3C65-6662-76F5
platform::PlatformStatus PowerMonitor::chargeRound(std::uint32_t nowMs)
{
    const auto report = charger_.status();
    const platform::PlatformStatus charge =
        keeper_.tick(faultsOf(report), instantOf(nowMs));
    status_.battery = keeper_.decision().battery;
    const platform::PlatformStatus read = storeCharger(report, nowMs);
    return charge.has_value() ? read : charge;
}

// uses-cert: stamp GOLD 2951-E44A-D4A4-29FC
platform::PlatformStatus PowerMonitor::storeCharger(
    const platform::PlatformResult<ChargerStatus>& report,
    std::uint32_t nowMs)
{
    if (observers_.charger != nullptr) {
        observers_.charger->onStatus(report, nowMs);
    }
    if (!report.has_value()) {
        status_.charger = ChargerHealth::Unknown;
        status_.chargerFaults.reset();
        status_.source = InputSource::Unknown;
        return std::unexpected(report.error());
    }
    status_.chargerFaults = report->faults;
    status_.source = report->source;
    status_.charger = report->faults.present.raw().value() == 0
        ? ChargerHealth::Ok
        : ChargerHealth::Fault;
    return {};
}

// uses-cert: stamp GOLD E28C-642F-081C-76A3
platform::PlatformStatus PowerMonitor::readGauge(std::uint32_t nowMs)
{
    const auto reading = gauge_.read();
    if (observers_.gauge != nullptr) {
        observers_.gauge->onReading(reading, nowMs);
    }
    status_.level.reset();
    if (!reading.has_value()) {
        status_.gauge = GaugePresence::Unknown;
        return std::unexpected(reading.error());
    }
    if (reading->presence == GaugePresence::Absent) {
        status_.gauge = GaugePresence::Absent;
    } else {
        status_.gauge = GaugePresence::Present;
        status_.level = reading->level;
    }
    return {};
}

}  // namespace power
