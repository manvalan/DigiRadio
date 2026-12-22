// uses-cert: stamp-file GOLD 63E4-0AF0-8DF8-6831
/// @file
/// Collection of the power status.
#include "power/power_monitor.hpp"

#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 2BDB-DF6F-4048-914D
platform::PlatformStatus PowerMonitor::poll(std::uint32_t nowMs)
{
    alert_.sample(nowMs);
    status_.alert = alert_.state();
    if (due(nowMs)) {
        readAtMs_ = nowMs;
        outcome_ = readChips();
    }
    return outcome_;
}

// uses-cert: stamp GOLD 7D4A-E533-8EAB-4064
const PowerStatus& PowerMonitor::last() const noexcept
{
    return status_;
}

// uses-cert: stamp GOLD B1BC-CFA4-2737-56C4
bool PowerMonitor::due(std::uint32_t nowMs) const noexcept
{
    return !readAtMs_.has_value() || nowMs - *readAtMs_ >= kPowerPoll.value();
}

// uses-cert: stamp GOLD 07E9-610E-F445-D41B
platform::PlatformStatus PowerMonitor::readChips()
{
    status_.battery = keeper_.fitted();
    const platform::PlatformStatus charge = keeper_.tick();
    const platform::PlatformStatus charger = readCharger();
    const platform::PlatformStatus gauge = readGauge();
    const platform::PlatformStatus read =
        charger.has_value() ? gauge : charger;
    return charge.has_value() ? read : charge;
}

// uses-cert: stamp GOLD 52AB-10B3-98DA-4D80
platform::PlatformStatus PowerMonitor::readCharger()
{
    const auto report = charger_.status();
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

// uses-cert: stamp GOLD 73B0-9630-E44A-B7F9
platform::PlatformStatus PowerMonitor::readGauge()
{
    const auto reading = gauge_.read();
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
