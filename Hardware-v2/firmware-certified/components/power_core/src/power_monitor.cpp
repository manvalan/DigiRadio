// uses-cert: stamp-file GOLD 980C-1D49-AB30-207D
/// @file
/// Collection of the power status.
#include "power/power_monitor.hpp"

#include "power/bq25896_registers.hpp"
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

/// The level with what the keeper did to the gauge; nothing without one.
// uses-cert: stamp GOLD 42C6-3A6D-0777-4913
std::optional<BatteryLevel> withService(std::optional<BatteryLevel> level,
                                        const GaugeService& service)
{
    if (level.has_value()) {
        level->service = service;
    }
    return level;
}

/// The charge of the level; nothing without one.
// uses-cert: stamp GOLD FFE7-1389-7922-01E0
std::optional<StateOfCharge> chargeIn(
    const std::optional<BatteryLevel>& level) noexcept
{
    if (!level.has_value()) {
        return std::nullopt;
    }
    return level->charge;
}

/// The regulation bits, or nothing when they cannot be read.
// uses-cert: stamp GOLD 49B9-C638-9E1D-99C7
std::optional<ChargerRegulation> regulationIn(Bq25896& charger)
{
    const auto read = charger.adc().regulation();
    if (!read.has_value()) {
        return std::nullopt;
    }
    return *read;
}

/// VBUS_GD, or nothing when it cannot be read.
// uses-cert: stamp GOLD 3F25-7F63-C025-A879
std::optional<VbusPresence> vbusOf(Bq25896& charger)
{
    const auto vbus = charger.adc().vbus();
    if (!vbus.has_value()) {
        return std::nullopt;
    }
    return *vbus;
}

}  // namespace

// uses-cert: stamp GOLD 7551-16F5-E920-2117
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

// uses-cert: stamp GOLD 4D99-D89B-722F-6ACA
void PowerMonitor::observe(const PowerObservers& observers) noexcept
{
    observers_ = observers;
}

// uses-cert: stamp GOLD 0B40-DF74-B74B-1286
const PowerStatus& PowerMonitor::last() const noexcept
{
    return status_;
}

// uses-cert: stamp GOLD 588D-6C55-A524-0B5A
bool PowerMonitor::due(std::uint32_t nowMs) const noexcept
{
    return !round_.atMs.has_value() ||
        nowMs - *round_.atMs >= kPowerPoll.value();
}

// uses-cert: stamp GOLD DB4B-DEDD-E68D-2693
platform::PlatformStatus PowerMonitor::readChips(std::uint32_t nowMs)
{
    const platform::PlatformStatus charger = chargeRound(nowMs);
    const platform::PlatformStatus gauge = readGauge(nowMs);
    publish();
    return charger.has_value() ? gauge : charger;
}

// uses-cert: stamp GOLD 511E-427D-41BB-9B0A
platform::PlatformStatus PowerMonitor::chargeRound(std::uint32_t nowMs)
{
    const auto report = charger_.status();
    const platform::PlatformStatus charge =
        keeper_.tick(faultsOf(report), instantOf(nowMs));
    status_.battery = keeper_.decision().battery;
    const platform::PlatformStatus read = storeCharger(report, nowMs);
    return charge.has_value() ? read : charge;
}

// uses-cert: stamp GOLD 2CF7-74D0-80EB-0CEB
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
                                     regulationIn(charger_)};
    status_.charger = report->faults.present.raw().value() == 0
        ? ChargerHealth::Ok
        : ChargerHealth::Fault;
    return {};
}

// uses-cert: stamp GOLD 879C-188C-27A6-BEF8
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

// uses-cert: stamp GOLD F44C-4CF2-EB87-1C7B
void PowerMonitor::publish()
{
    dropUnpowered();
    keeper_.noteCharge(chargeIn(status_.level));
    if (observers_.status != nullptr) {
        observers_.status->onRound(status_, keeper_.decision());
    }
}

// uses-cert: stamp GOLD 5764-5746-F3B6-D95A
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

// uses-cert: stamp GOLD E34E-5093-4552-459D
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
