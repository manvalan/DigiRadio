// uses-cert: stamp-file GOLD 8E47-6D21-9AE0-F0BF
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

// uses-cert: stamp GOLD 9327-7EEE-285B-D6F5
platform::PlatformStatus PowerMonitor::readGauge()
{
    const auto reading = gauge_.read();
    status_.level.reset();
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
