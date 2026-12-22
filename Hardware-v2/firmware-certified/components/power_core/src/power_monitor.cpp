// uses-cert: stamp-file GOLD D8AD-B04D-F0C6-85F5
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

// uses-cert: stamp GOLD 454B-5DE5-2D39-008F
bool PowerMonitor::due(std::uint32_t nowMs) const noexcept
{
    return !readAtMs_.has_value() || nowMs - *readAtMs_ >= kPowerPoll.value();
}

// uses-cert: stamp GOLD 090B-0A93-201C-FEC0
platform::PlatformStatus PowerMonitor::readChips()
{
    const platform::PlatformStatus charger = readCharger();
    const platform::PlatformStatus gauge = readGauge();
    return charger.has_value() ? gauge : charger;
}

// uses-cert: stamp GOLD A593-8040-A22D-A8D9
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

// uses-cert: stamp GOLD D2DD-13FB-EEE8-4595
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
