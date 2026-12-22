// uses-cert: stamp-file GOLD 793B-E383-9546-BDA9
/// @file
/// Collection of the power status.
#include "power/power_monitor.hpp"

#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD A50F-8431-5B25-0CAA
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

// uses-cert: stamp GOLD 3522-4084-C149-A08C
void PowerMonitor::observe(const PowerObservers& observers) noexcept
{
    observers_ = observers;
}

// uses-cert: stamp GOLD 3561-3382-2279-FD3F
const PowerStatus& PowerMonitor::last() const noexcept
{
    return status_;
}

// uses-cert: stamp GOLD F785-4788-011F-F032
bool PowerMonitor::due(std::uint32_t nowMs) const noexcept
{
    return !round_.atMs.has_value() || nowMs - *round_.atMs >= kPowerPollMs;
}

// uses-cert: stamp GOLD B273-6172-ECA1-20F6
platform::PlatformStatus PowerMonitor::readChips(std::uint32_t nowMs)
{
    const platform::PlatformStatus charger = readCharger(nowMs);
    const platform::PlatformStatus gauge = readGauge(nowMs);
    return charger.has_value() ? gauge : charger;
}

// uses-cert: stamp GOLD 72B8-B94B-478D-E855
platform::PlatformStatus PowerMonitor::readCharger(std::uint32_t nowMs)
{
    const auto report = charger_.status();
    if (observers_.charger != nullptr) {
        observers_.charger->onStatus(report, nowMs);
    }
    if (!report.has_value()) {
        status_.charger = ChargerHealth::Unknown;
        status_.chargerFaults = {};
        return std::unexpected(report.error());
    }
    status_.chargerFaults = report->faults;
    status_.charger = report->faults.current == 0 ? ChargerHealth::Ok
                                                  : ChargerHealth::Fault;
    return {};
}

// uses-cert: stamp GOLD 35F7-93D6-5BD1-1491
platform::PlatformStatus PowerMonitor::readGauge(std::uint32_t nowMs)
{
    const auto reading = gauge_.read();
    if (observers_.gauge != nullptr) {
        observers_.gauge->onReading(reading, nowMs);
    }
    status_.level = {};
    if (!reading.has_value()) {
        status_.gauge = GaugeHealth::Unknown;
        return std::unexpected(reading.error());
    }
    if (reading->state == GaugeState::Absent) {
        status_.gauge = GaugeHealth::Absent;
    } else {
        status_.gauge = GaugeHealth::Present;
        status_.level = reading->level;
    }
    return {};
}

}  // namespace power
