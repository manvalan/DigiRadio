// uses-cert: stamp-file GOLD D860-3909-7A97-39DE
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

// uses-cert: stamp GOLD 0BEF-7D22-F9CC-4510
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

// uses-cert: stamp GOLD 55D8-30B0-D570-EF19
void PowerMonitor::observe(const PowerObservers& observers) noexcept
{
    observers_ = observers;
}

// uses-cert: stamp GOLD 52F6-0606-8A70-6185
const PowerStatus& PowerMonitor::last() const noexcept
{
    return status_;
}

// uses-cert: stamp GOLD 5818-187B-E8B5-92D1
bool PowerMonitor::due(std::uint32_t nowMs) const noexcept
{
    return !round_.atMs.has_value() ||
        nowMs - *round_.atMs >= kPowerPoll.value();
}

// uses-cert: stamp GOLD 3E14-33A4-F881-5A93
platform::PlatformStatus PowerMonitor::readChips(std::uint32_t nowMs)
{
    const platform::PlatformStatus charger = chargeRound(nowMs);
    const platform::PlatformStatus gauge = readGauge(nowMs);
    publish();
    return charger.has_value() ? gauge : charger;
}

// uses-cert: stamp GOLD 968E-1003-E655-7D0A
platform::PlatformStatus PowerMonitor::chargeRound(std::uint32_t nowMs)
{
    const auto report = charger_.status();
    const platform::PlatformStatus charge =
        keeper_.tick(faultsOf(report), instantOf(nowMs));
    status_.battery = keeper_.decision().battery;
    const platform::PlatformStatus read = storeCharger(report, nowMs);
    return charge.has_value() ? read : charge;
}

// uses-cert: stamp GOLD AF3B-438D-E33B-B0A0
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

// uses-cert: stamp GOLD 8E0C-8FA2-B582-F478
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

// uses-cert: stamp GOLD 1187-FA4A-CC9A-87BC
void PowerMonitor::publish()
{
    dropUnpowered();
    keeper_.noteCharge(chargeIn(status_.level));
    if (observers_.status != nullptr) {
        observers_.status->onRound(status_, keeper_.decision());
    }
}

// uses-cert: stamp GOLD 6EA1-06F5-7C34-6F88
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

// uses-cert: stamp GOLD 3833-39A2-50FA-1B77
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
