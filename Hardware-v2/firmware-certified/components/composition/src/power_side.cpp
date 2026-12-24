// uses-cert: stamp-file GOLD 11E3-19B9-8D43-30B8
/// @file
/// The charge keeper, the power monitor and the analog control, built once
/// the start knows how the charger start-up ended.

#include "composition/power_side.hpp"

#include <cstdint>
#include <expected>

namespace composition {

// uses-cert: stamp GOLD 7C97-FAAD-91B3-55D3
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

// uses-cert: stamp GOLD 70E4-6AB3-16EB-029B
PowerSide::PowerSide(const PowerParts& parts,
                     const commands::CommandDispatcher& dispatcher) noexcept
    : parts_{parts},
      dispatcher_{dispatcher},
      late_{parts.preference},
      full_{power::FullMark{parts.conditions.fullCharge}}
{
}

// uses-cert: stamp GOLD CF1C-4B39-F15F-17C0
void PowerSide::start(const StartFacts& facts)
{
    runtime_.emplace(parts_, latches_, facts, dispatcher_);
    late_.attach(runtime_->control);
    full_.mark.begin();
    full_.listener = facts.observers.full;
}

// uses-cert: stamp GOLD B75D-114D-AAF0-C61C
platform::PlatformStatus PowerSide::markBootComplete(
    core::Instant<core::ms> now)
{
    if (!runtime_) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return runtime_->autoPolicy.markBootComplete(now);
}

// uses-cert: stamp GOLD 11C5-346F-D40B-9B16
power::IAnalogControl& PowerSide::control() noexcept
{
    return late_;
}

// uses-cert: stamp GOLD 4B25-2F02-0A03-BA68
const power::BatteryLatch& PowerSide::battery() const noexcept
{
    return latches_.battery;
}

// uses-cert: stamp GOLD C251-04FB-2F68-E7F0
void PowerSide::tick(core::Instant<core::ms> now)
{
    if (!runtime_) {
        return;
    }
    noteTemperature(now);
    static_cast<void>(runtime_->monitor.poll(
        static_cast<std::uint32_t>(now.fromOrigin().value())));
    noteFullCharge();
    runtime_->cutoff.apply(runtime_->monitor.last(), now);
    applyBootPreset(now);
}

// uses-cert: stamp GOLD EEDA-706E-AEBE-7133
void PowerSide::noteFullCharge()
{
    const power::PowerStatus& status = runtime_->monitor.last();
    if (status.reading) {
        std::optional<power::StateOfCharge> charge;
        if (status.level) {
            charge = status.level->charge;
        }
        full_.mark.observe({status.reading->status, charge,
                            runtime_->keeper.decision().state});
    }
    if (full_.listener != nullptr) {
        full_.listener->onFullCharge(full_.mark.full());
    }
}

// uses-cert: stamp GOLD B0AB-503F-5E1E-2A7A
void PowerSide::noteTemperature(core::Instant<core::ms> now)
{
    runtime_->die.poll(parts_.conditions.temperature, now);
    runtime_->keeper.noteTemperature(runtime_->die.note());
}

// uses-cert: stamp GOLD 2E50-A1F4-F77E-E00F
void PowerSide::applyBootPreset(core::Instant<core::ms> now)
{
    const auto token = dispatcher_.presetToken(
        runtime_->autoPolicy, commands::PresetReason::Boot, now);
    if (token) {
        static_cast<void>(runtime_->control.turnOn(*token, now));
    }
}

}  // namespace composition
