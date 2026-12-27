// uses-cert: stamp-file GOLD 7A0A-52F7-FFCF-3FC9
/// @file
/// Collection of the power status.
#include "power/power_monitor.hpp"

#include "power/bq25896_registers.hpp"
#include "power/power_constants.hpp"

namespace power {

namespace {

/// The faults of a reading; nothing when the charger was not read.
// uses-cert: stamp GOLD B803-F6DD-2418-966A
std::optional<FaultReading> faultsOf(
    const platform::PlatformResult<ChargerStatus>& report) noexcept
{
    if (!report.has_value()) {
        return std::nullopt;
    }
    return report->faults;
}

/// The reading of the monitor clock as an instant.
// uses-cert: stamp GOLD E358-E1F7-C362-08C7
core::Instant<core::ms> instantOf(std::uint32_t nowMs) noexcept
{
    return core::Instant<core::ms>{core::Delay<core::ms>{nowMs}};
}

/// The level with what the keeper did to the gauge; nothing without one.
// uses-cert: stamp GOLD AC39-C520-6072-487A
std::optional<BatteryLevel> withService(std::optional<BatteryLevel> level,
                                        const GaugeService& service)
{
    if (level.has_value()) {
        level->service = service;
    }
    return level;
}

/// The charge of the level; nothing without one.
// uses-cert: stamp GOLD 3FCF-757C-E187-0B8E
std::optional<StateOfCharge> chargeIn(
    const std::optional<BatteryLevel>& level) noexcept
{
    if (!level.has_value()) {
        return std::nullopt;
    }
    return level->charge;
}

/// The regulation bits, or nothing when they cannot be read.
// uses-cert: stamp GOLD 03BD-823B-A2B0-77C2
std::optional<ChargerRegulation> regulationIn(Bq25896& charger)
{
    const auto read = charger.adc().regulation();
    if (!read.has_value()) {
        return std::nullopt;
    }
    return *read;
}

/// VBUS_GD, or nothing when it cannot be read.
// uses-cert: stamp GOLD 16E4-57A5-4135-96D1
std::optional<VbusPresence> vbusOf(Bq25896& charger)
{
    const auto vbus = charger.adc().vbus();
    if (!vbus.has_value()) {
        return std::nullopt;
    }
    return *vbus;
}

}  // namespace

// uses-cert: stamp GOLD EA1D-1CE7-4682-B883
platform::PlatformStatus PowerMonitor::poll(core::Instant<core::ms> now)
{
    // The alert and the observers still count milliseconds in 32 bits,
    // which wrap after 49 days, as they did before.
    const auto nowMs = static_cast<std::uint32_t>(now.fromOrigin().value());
    alert_.sample(nowMs);
    status_.alert = alert_.state();
    if (due(now)) {
        round_.at = now;
        round_.outcome = readChips(nowMs);
    }
    return round_.outcome;
}

// uses-cert: stamp GOLD B8B3-0651-BBD9-5F07
void PowerMonitor::observe(const PowerObservers& observers) noexcept
{
    observers_ = observers;
}

// uses-cert: stamp GOLD 6652-AC41-A3DA-5ACF
const PowerStatus& PowerMonitor::last() const noexcept
{
    return status_;
}

// uses-cert: stamp GOLD 14F2-5D89-AE77-5875
bool PowerMonitor::due(core::Instant<core::ms> now) const noexcept
{
    return !round_.at.has_value() || now - *round_.at >= kPowerPoll;
}

// uses-cert: stamp GOLD E285-26EA-3CE3-E6FB
platform::PlatformStatus PowerMonitor::readChips(std::uint32_t nowMs)
{
    const platform::PlatformStatus charger = chargeRound(nowMs);
    const platform::PlatformStatus gauge = readGauge(nowMs);
    publish();
    return charger.has_value() ? gauge : charger;
}

// uses-cert: stamp GOLD 6DD3-115D-0075-49E0
platform::PlatformStatus PowerMonitor::chargeRound(std::uint32_t nowMs)
{
    const auto report = charger_.status();
    const platform::PlatformStatus charge =
        keeper_.tick(faultsOf(report), instantOf(nowMs));
    status_.battery = keeper_.decision().battery;
    const platform::PlatformStatus read = storeCharger(report, nowMs);
    return charge.has_value() ? read : charge;
}

// uses-cert: stamp GOLD 5832-B1FC-9DA0-7AA3
platform::PlatformStatus PowerMonitor::storeCharger(
    const platform::PlatformResult<ChargerStatus>& report,
    std::uint32_t nowMs)
{
    if (observers_.charger != nullptr) {
        observers_.charger->onStatus(report, nowMs);
    }
    if (!report.has_value()) {
        status_.charger = ChargerHealth::Unknown;
        status_.reading.reset();
        round_.conversion = Conversion::None;
        return std::unexpected(report.error());
    }
    status_.reading = ChargerReading{*report, vbusOf(charger_), convert(),
                                     regulationIn(charger_), *round_.at};
    status_.charger = report->faults.present.raw().value() == 0
        ? ChargerHealth::Ok
        : ChargerHealth::Fault;
    return {};
}

// uses-cert: stamp GOLD 62A4-2196-5686-A76E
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
        gauge_.forget();
        return std::unexpected(reading.error());
    }
    status_.gauge = reading->presence;
    if (reading->presence == GaugePresence::Present) {
        gauge_.service();
    } else {
        gauge_.forget();
    }
    status_.level = withService(reading->level, gauge_.last());
    return {};
}

// uses-cert: stamp GOLD 0BE6-F4BA-DA79-B098
void PowerMonitor::publish()
{
    dropUnpowered();
    keeper_.noteCharge(chargeIn(status_.level));
    if (observers_.status != nullptr) {
        observers_.status->onRound(status_, keeper_.decision());
    }
}

// uses-cert: stamp GOLD DF7D-A5B9-9F2D-6158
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

// uses-cert: stamp GOLD AACB-EAB2-3758-1143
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
