// uses-cert: stamp-file GOLD 37BB-9D4C-C144-A779
/// @file
/// Collection of the power status.
#include "power/power_monitor.hpp"

#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD E9E7-B6A0-CAFE-2D57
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

// uses-cert: stamp GOLD AEA5-D563-1ACC-7049
void PowerMonitor::observe(const PowerObservers& observers) noexcept
{
    observers_ = observers;
}

// uses-cert: stamp GOLD 2306-4671-68B7-8385
const PowerStatus& PowerMonitor::last() const noexcept
{
    return status_;
}

// uses-cert: stamp GOLD 2207-7B34-EA63-8708
bool PowerMonitor::due(std::uint32_t nowMs) const noexcept
{
    return !round_.atMs.has_value() ||
        nowMs - *round_.atMs >= kPowerPoll.value();
}

// uses-cert: stamp GOLD 98CC-8262-1E94-4D0D
platform::PlatformStatus PowerMonitor::readChips(std::uint32_t nowMs)
{
    status_.battery = keeper_.fitted();
    const platform::PlatformStatus charge = keeper_.tick();
    const platform::PlatformStatus charger = readCharger(nowMs);
    const platform::PlatformStatus gauge = readGauge(nowMs);
    const platform::PlatformStatus read =
        charger.has_value() ? gauge : charger;
    return charge.has_value() ? read : charge;
}

// uses-cert: stamp GOLD 4907-A62B-E3A1-26FF
platform::PlatformStatus PowerMonitor::readCharger(std::uint32_t nowMs)
{
    const auto report = charger_.status();
    if (observers_.charger != nullptr) {
        observers_.charger->onStatus(report, nowMs);
    }
    if (!report.has_value()) {
        status_.charger = ChargerHealth::Unknown;
        status_.chargerFaults.reset();
        return std::unexpected(report.error());
    }
    status_.chargerFaults = report->faults;
    status_.charger = report->faults.present.raw().value() == 0
        ? ChargerHealth::Ok
        : ChargerHealth::Fault;
    return {};
}

// uses-cert: stamp GOLD 1C05-D466-FF3C-70B8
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
