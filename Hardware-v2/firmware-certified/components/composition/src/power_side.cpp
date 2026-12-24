// uses-cert: stamp-file GOLD F685-2FDF-D756-1F79
/// @file
/// The charge keeper, the power monitor and the analog control, built once
/// the start knows how the charger start-up ended.

#include "composition/power_side.hpp"

#include <cstdint>
#include <expected>

namespace composition {

// uses-cert: stamp GOLD DCFA-6199-1857-2149
PowerRuntime::PowerRuntime(
    const PowerParts& parts, PowerLatches& latches, const StartFacts& facts,
    const commands::CommandDispatcher& dispatcher) noexcept
    : keeper(power::ChargeKeeperParts{.charger = parts.charger,
                                      .fitment = parts.fitment,
                                      .safety = facts.charge,
                                      .limit = parts.limit}),
      monitor(parts.charger, parts.gauge, parts.alert, keeper),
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

// uses-cert: stamp GOLD 5CD8-0388-0ABB-FB54
PowerSide::PowerSide(const PowerParts& parts,
                     const commands::CommandDispatcher& dispatcher) noexcept
    : parts_{parts}, dispatcher_{dispatcher}, late_{parts.preference}
{
}

// uses-cert: stamp GOLD 3360-22C1-A621-A2A7
void PowerSide::start(const StartFacts& facts)
{
    runtime_.emplace(parts_, latches_, facts, dispatcher_);
    late_.attach(runtime_->control);
}

// uses-cert: stamp GOLD 9773-2DB6-EC37-BFFB
platform::PlatformStatus PowerSide::markBootComplete(
    core::Instant<core::ms> now)
{
    if (!runtime_) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return runtime_->autoPolicy.markBootComplete(now);
}

// uses-cert: stamp GOLD 4850-D9B7-7BAC-DBCF
power::IAnalogControl& PowerSide::control() noexcept
{
    return late_;
}

// uses-cert: stamp GOLD CDB4-5131-7EEF-9C69
void PowerSide::tick(core::Instant<core::ms> now)
{
    if (!runtime_) {
        return;
    }
    static_cast<void>(runtime_->monitor.poll(
        static_cast<std::uint32_t>(now.fromOrigin().value())));
    runtime_->cutoff.apply(runtime_->monitor.last(), now);
    applyBootPreset(now);
}

// uses-cert: stamp GOLD C835-DF3B-0B7A-6669
void PowerSide::applyBootPreset(core::Instant<core::ms> now)
{
    const auto token = dispatcher_.presetToken(
        runtime_->autoPolicy, commands::PresetReason::Boot, now);
    if (token) {
        static_cast<void>(runtime_->control.turnOn(*token, now));
    }
}

}  // namespace composition
