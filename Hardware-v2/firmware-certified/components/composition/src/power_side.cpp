// uses-cert: stamp-file GOLD 282A-728B-EBE4-71A4
/// @file
/// The charge keeper, the power monitor and the analog control, built once
/// the start knows how the charger start-up ended.

#include "composition/power_side.hpp"

#include <cstdint>
#include <expected>

namespace composition {

// uses-cert: stamp GOLD 4CCD-B262-EC34-2081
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
             BatteryListeners{latches.battery, facts.observers.battery},
             parts.charger)
{
    monitor.observe(facts.observers);
}

// uses-cert: stamp GOLD 6505-65E9-64E2-2CEB
PowerSide::PowerSide(const PowerParts& parts,
                     const commands::CommandDispatcher& dispatcher) noexcept
    : parts_{parts}, dispatcher_{dispatcher}, late_{parts.preference}
{
}

// uses-cert: stamp GOLD 9EED-09E3-0EC8-7B5F
void PowerSide::start(const StartFacts& facts)
{
    runtime_.emplace(parts_, latches_, facts, dispatcher_);
    late_.attach(runtime_->control);
}

// uses-cert: stamp GOLD BC04-0913-01C9-59D8
platform::PlatformStatus PowerSide::markBootComplete(
    core::Instant<core::ms> now)
{
    if (!runtime_) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return runtime_->autoPolicy.markBootComplete(now);
}

// uses-cert: stamp GOLD 408C-EFCF-F463-6B18
power::IAnalogControl& PowerSide::control() noexcept
{
    return late_;
}

// uses-cert: stamp GOLD 2DCD-D65B-A1AF-CD17
const power::BatteryLatch& PowerSide::battery() const noexcept
{
    return latches_.battery;
}

// uses-cert: stamp GOLD C76A-4907-BBB8-8669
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

// uses-cert: stamp GOLD 8798-194B-0461-A258
void PowerSide::noteTemperature(core::Instant<core::ms> now)
{
    runtime_->die.poll(parts_.conditions.temperature, now);
    runtime_->keeper.noteTemperature(runtime_->die.note());
}

// uses-cert: stamp GOLD CFDD-E8A0-B5DB-52F1
void PowerSide::applyBootPreset(core::Instant<core::ms> now)
{
    const auto token = dispatcher_.presetToken(
        runtime_->autoPolicy, commands::PresetReason::Boot, now);
    if (token) {
        static_cast<void>(runtime_->control.turnOn(*token, now));
    }
}

}  // namespace composition
