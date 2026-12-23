// uses-cert: stamp-file GOLD 9092-A14C-385E-52F6
/// @file
/// Collection of the power status.
#include "power/power_monitor.hpp"

#include "power/bq25896_registers.hpp"
#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 642C-E074-D1FC-402F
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

// uses-cert: stamp GOLD 81DD-53F8-757E-AE70
void PowerMonitor::observe(const PowerObservers& observers) noexcept
{
    observers_ = observers;
}

// uses-cert: stamp GOLD 92FA-8061-CAAB-D467
const PowerStatus& PowerMonitor::last() const noexcept
{
    return status_;
}

// uses-cert: stamp GOLD AAC9-8B16-3CF0-1B9E
bool PowerMonitor::due(std::uint32_t nowMs) const noexcept
{
    return !round_.atMs.has_value() ||
        nowMs - *round_.atMs >= kPowerPoll.value();
}

// uses-cert: stamp GOLD B036-BD4C-F9CB-9C64
platform::PlatformStatus PowerMonitor::readChips(std::uint32_t nowMs)
{
    status_.battery = keeper_.fitted();
    const platform::PlatformStatus charge = keeper_.tick();
    const platform::PlatformStatus charger = readCharger(nowMs);
    const platform::PlatformStatus gauge = readGauge(nowMs);
    publish();
    const platform::PlatformStatus read =
        charger.has_value() ? gauge : charger;
    return charge.has_value() ? read : charge;
}

// uses-cert: stamp GOLD 119A-C507-CA65-635D
platform::PlatformStatus PowerMonitor::readCharger(std::uint32_t nowMs)
{
    const auto report = charger_.status();
    if (observers_.charger != nullptr) {
        observers_.charger->onStatus(report, nowMs);
    }
    if (!report.has_value()) {
        status_.charger = ChargerHealth::Unknown;
        status_.reading.reset();
        round_.conversion = Conversion::None;
        return std::unexpected(report.error());
    }
    status_.reading = ChargerReading{*report, readVbus(), convert()};
    status_.charger = report->faults.present.raw().value() == 0
        ? ChargerHealth::Ok
        : ChargerHealth::Fault;
    return {};
}

// uses-cert: stamp GOLD 4732-9F2F-4705-37B7
platform::PlatformStatus PowerMonitor::readGauge(std::uint32_t nowMs)
{
    const auto reading = gauge_.read();
    if (observers_.gauge != nullptr) {
        observers_.gauge->onReading(reading, nowMs);
    }
    status_.level.reset();
    status_.gaugeFault = diagFault(reading);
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

// uses-cert: stamp GOLD 602B-AA9D-DA8D-36A5
void PowerMonitor::publish()
{
    dropUnpowered();
    if (observers_.status != nullptr) {
        observers_.status->onRound(status_);
    }
}

// uses-cert: stamp GOLD 816C-641E-54F1-1471
std::optional<ChargerMeasurements> PowerMonitor::convert()
{
    std::optional<ChargerMeasurements> taken;
    if (round_.conversion == Conversion::Started) {
        taken = charger_.adc().measurements().value_or(std::nullopt);
    }
    round_.conversion = charger_.adc().startConversion().has_value()
        ? Conversion::Started
        : Conversion::None;
    return taken;
}

// uses-cert: stamp GOLD 9EB6-DF65-45E1-FBED
std::optional<VbusPresence> PowerMonitor::readVbus()
{
    const auto vbus = charger_.adc().vbus();
    if (!vbus.has_value()) {
        return std::nullopt;
    }
    return *vbus;
}

// uses-cert: stamp GOLD 8E32-1324-3D49-32E6
void PowerMonitor::dropUnpowered() noexcept
{
    if (!status_.reading || !status_.level) {
        return;
    }
    if (status_.reading->status.input == InputPower::NotGood &&
        status_.level->voltage <= kSafeSysMin) {
        status_.reading->measured.reset();
    }
}

}  // namespace power
