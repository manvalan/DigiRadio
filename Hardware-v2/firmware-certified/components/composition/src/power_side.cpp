// uses-cert: stamp-file GOLD CC5C-0D01-65E8-9B08
/// @file
/// The charge keeper, the power monitor and the analog control, built once
/// the start knows how the charger start-up ended.

#include "composition/power_side.hpp"

#include <cstdint>
#include <expected>

namespace composition {

// uses-cert: stamp GOLD 6673-A5B3-582F-FDA4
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

// uses-cert: stamp GOLD DC4F-0B69-E2E9-1EF6
PowerSide::PowerSide(const PowerParts& parts,
                     const commands::CommandDispatcher& dispatcher) noexcept
    : parts_{parts}, dispatcher_{dispatcher}, late_{parts.preference}
{
}

// uses-cert: stamp GOLD C03F-46AB-07F0-EC7B
void PowerSide::start(const StartFacts& facts)
{
    runtime_.emplace(parts_, latches_, facts, dispatcher_);
    late_.attach(runtime_->control);
}

// uses-cert: stamp GOLD FD8C-55FA-794F-C965
platform::PlatformStatus PowerSide::markBootComplete(
    core::Instant<core::ms> now)
{
    if (!runtime_) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return runtime_->autoPolicy.markBootComplete(now);
}

// uses-cert: stamp GOLD BE93-2775-E4AA-B9BD
power::IAnalogControl& PowerSide::control() noexcept
{
    return late_;
}

// uses-cert: stamp GOLD 99DD-92D1-58E0-DB4C
const power::BatteryLatch& PowerSide::battery() const noexcept
{
    return latches_.battery;
}

// uses-cert: stamp GOLD 25C7-4145-5692-FF41
void PowerSide::tick(core::Instant<core::ms> now)
{
    if (!runtime_) {
        return;
    }
    noteTemperature(now);
    static_cast<void>(runtime_->monitor.poll(
        static_cast<std::uint32_t>(now.fromOrigin().value())));
    runtime_->cutoff.apply(runtime_->monitor.last(), now);
    applyBootPreset(now);
}

// uses-cert: stamp GOLD D05F-B086-EFB1-6F00
void PowerSide::noteTemperature(core::Instant<core::ms> now)
{
    runtime_->die.poll(parts_.conditions.temperature, now);
    runtime_->keeper.noteTemperature(runtime_->die.note());
}

// uses-cert: stamp GOLD FB11-7B69-9C73-6DB0
void PowerSide::applyBootPreset(core::Instant<core::ms> now)
{
    const auto token = dispatcher_.presetToken(
        runtime_->autoPolicy, commands::PresetReason::Boot, now);
    if (token) {
        static_cast<void>(runtime_->control.turnOn(*token, now));
    }
}

}  // namespace composition
