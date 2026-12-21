// uses-cert: stamp-file GOLD 19BE-52A2-8F34-1CE0
/// @file
/// Collection of the power status.
#include "power/power_monitor.hpp"

#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD C23C-1E5E-4250-7CB9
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

// uses-cert: stamp GOLD 0DB0-F2CE-9056-DB92
const PowerStatus& PowerMonitor::last() const noexcept
{
    return status_;
}

// uses-cert: stamp GOLD 30BB-3E66-5007-ECAC
bool PowerMonitor::due(std::uint32_t nowMs) const noexcept
{
    return !readAtMs_.has_value() || nowMs - *readAtMs_ >= kPowerPollMs;
}

// uses-cert: stamp GOLD 090B-0A93-201C-FEC0
platform::PlatformStatus PowerMonitor::readChips()
{
    const platform::PlatformStatus charger = readCharger();
    const platform::PlatformStatus gauge = readGauge();
    return charger.has_value() ? gauge : charger;
}

// uses-cert: stamp GOLD 16A2-EC98-16F8-B416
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

// uses-cert: stamp GOLD 3BD7-D60F-469F-2D0F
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
