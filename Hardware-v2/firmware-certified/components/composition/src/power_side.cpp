// uses-cert: stamp-file GOLD 014E-8070-91FC-9BCA
/// @file
/// The charge keeper, the power monitor and the analog control, built once
/// the start knows how the charger start-up ended.

#include "composition/power_side.hpp"

#include <cstdint>
#include <expected>

namespace composition {

// uses-cert: stamp GOLD 6BBA-CD9B-8748-E8D1
PowerRuntime::PowerRuntime(
    const PowerParts& parts, PowerLatches& latches, const StartFacts& facts,
    const commands::CommandDispatcher& dispatcher) noexcept
    : keeper(power::ChargeKeeperParts{.charger = parts.charger,
                                      .fitment = parts.conditions.fitment,
                                      .safety = facts.charge,
                                      .limit = parts.limit}),
      gaugeKeeper(parts.gauge),
      monitor(parts.charger, gaugeKeeper, parts.alert, keeper),
      control(parts.gate, facts.charge,
              power::PresetSources{.preference = parts.preference,
                                   .latch = latches.preset,
                                   .battery = latches.battery}),
      autoPolicy(power::AnalogAutoParts{.preference = parts.preference,
                                        .charge = facts.charge,
                                        .gate = parts.gate,
                                        .guard = facts.guard,
                                        .preset = latches.preset}),
      cutoff(facts.cutoff, AnalogOffPath{dispatcher, control},
             BatteryListeners{latches.battery, facts.observers.battery})
{
    monitor.observe(facts.observers);
}

// uses-cert: stamp GOLD 0098-B219-6302-B65B
PowerSide::PowerSide(const PowerParts& parts,
                     const commands::CommandDispatcher& dispatcher) noexcept
    : parts_{parts}, dispatcher_{dispatcher}, late_{parts.preference}
{
}

// uses-cert: stamp GOLD 764D-E099-EFD2-3EBF
void PowerSide::start(const StartFacts& facts)
{
    runtime_.emplace(parts_, latches_, facts, dispatcher_);
    late_.attach(runtime_->control);
}

// uses-cert: stamp GOLD B332-D987-7172-D71B
platform::PlatformStatus PowerSide::markBootComplete(
    core::Instant<core::ms> now)
{
    if (!runtime_) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return runtime_->autoPolicy.markBootComplete(now);
}

// uses-cert: stamp GOLD EBBB-D442-4D84-B62E
power::IAnalogControl& PowerSide::control() noexcept
{
    return late_;
}

// uses-cert: stamp GOLD 3ED6-60F8-969B-9BC5
const power::BatteryLatch& PowerSide::battery() const noexcept
{
    return latches_.battery;
}

// uses-cert: stamp GOLD 993C-64A6-79E8-969F
void PowerSide::tick(core::Instant<core::ms> now)
{
    if (!runtime_) {
        return;
    }
    noteTemperature();
    static_cast<void>(runtime_->monitor.poll(
        static_cast<std::uint32_t>(now.fromOrigin().value())));
    runtime_->cutoff.apply(runtime_->monitor.last(), now);
    applyBootPreset(now);
}

// uses-cert: stamp GOLD D8EA-F081-017D-19E3
void PowerSide::noteTemperature()
{
    const auto reading = parts_.conditions.temperature.read();
    runtime_->temperatureRule.observe(reading);
    runtime_->keeper.noteTemperature(
        {reading, runtime_->temperatureRule.verdict()});
}

// uses-cert: stamp GOLD 6F70-0E98-9A94-E50C
void PowerSide::applyBootPreset(core::Instant<core::ms> now)
{
    const auto token = dispatcher_.presetToken(
        runtime_->autoPolicy, commands::PresetReason::Boot, now);
    if (token) {
        static_cast<void>(runtime_->control.turnOn(*token, now));
    }
}

}  // namespace composition
