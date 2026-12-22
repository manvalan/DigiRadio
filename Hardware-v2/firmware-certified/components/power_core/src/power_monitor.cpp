// uses-cert: stamp-file GOLD B76D-2EFA-40D6-B46F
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

// uses-cert: stamp GOLD E23E-79DC-7A1C-E11E
bool PowerMonitor::due(std::uint32_t nowMs) const noexcept
{
    return !readAtMs_.has_value() || nowMs - *readAtMs_ >= kPowerPollMs;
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

// uses-cert: stamp GOLD 4B99-236D-D7CE-D0BA
platform::PlatformStatus PowerMonitor::readCharger()
{
    const auto report = charger_.status();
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

// uses-cert: stamp GOLD 1C36-E134-3D74-9EAA
platform::PlatformStatus PowerMonitor::readGauge()
{
    const auto reading = gauge_.read();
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
