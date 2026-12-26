// uses-cert: stamp-file GOLD 25CF-B20F-1889-994F
/// @file
/// The charge keeper, the power monitor and the analog control, built once
/// the start knows how the charger start-up ended.

#include "composition/power_side.hpp"

#include <cstdint>
#include <expected>

namespace composition {

// uses-cert: stamp GOLD 1D99-07C5-326A-6575
PowerRuntime::PowerRuntime(
    const PowerParts& parts, PowerLatches& latches, const StartFacts& facts,
    const commands::CommandDispatcher& dispatcher) noexcept
    : keeper(power::ChargeKeeperParts{.charger = parts.charger,
                                      .fitment = parts.conditions.fitment,
                                      .safety = facts.charge,
                                      .limit = parts.limit,
                                      .gauge = &parts.conditions.gaugeSeen}),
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

// uses-cert: stamp GOLD 2A2D-3AE2-7427-679E
PowerSide::PowerSide(const PowerParts& parts,
                     const commands::CommandDispatcher& dispatcher) noexcept
    : parts_{parts},
      dispatcher_{dispatcher},
      late_{parts.preference},
      full_{power::FullMark{parts.conditions.fullCharge}}
{
}

// uses-cert: stamp GOLD 9F8F-B1E7-A035-9040
void PowerSide::start(const StartFacts& facts)
{
    runtime_.emplace(parts_, latches_, facts, dispatcher_);
    runtime_->die.calibrate(parts_.conditions.calibration);
    late_.attach(runtime_->control);
    full_.mark.begin();
    full_.listener = facts.observers.full;
}

// uses-cert: stamp GOLD 1672-B81D-C60A-C967
platform::PlatformStatus PowerSide::markBootComplete(
    core::Instant<core::ms> now)
{
    if (!runtime_) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return runtime_->autoPolicy.markBootComplete(now);
}

// uses-cert: stamp GOLD 402C-BFC0-DEDE-3F56
power::IAnalogControl& PowerSide::control() noexcept
{
    return late_;
}

// uses-cert: stamp GOLD 1383-6731-6382-CCEF
const power::BatteryLatch& PowerSide::battery() const noexcept
{
    return latches_.battery;
}

// uses-cert: stamp GOLD F473-587E-0844-5F08
void PowerSide::tick(core::Instant<core::ms> now)
{
    if (!runtime_) {
        return;
    }
    noteTemperature(now);
    static_cast<void>(runtime_->monitor.poll(
        static_cast<std::uint32_t>(now.fromOrigin().value())));
    parts_.conditions.gaugeSeen.observe(runtime_->monitor.last().gauge, now);
    noteFullCharge();
    runtime_->cutoff.apply(runtime_->monitor.last(), now);
    applyBootPreset(now);
}

// uses-cert: stamp GOLD ACEE-48C5-424E-B7E1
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

// uses-cert: stamp GOLD A5F6-43BD-00B2-DFA7
void PowerSide::noteTemperature(core::Instant<core::ms> now)
{
    runtime_->die.poll(parts_.conditions.temperature, now);
    runtime_->keeper.noteTemperature(runtime_->die.note());
}

// uses-cert: stamp GOLD 0E86-A7F7-65C7-5F50
void PowerSide::applyBootPreset(core::Instant<core::ms> now)
{
    const auto token = dispatcher_.presetToken(
        runtime_->autoPolicy, commands::PresetReason::Boot, now);
    if (token) {
        static_cast<void>(runtime_->control.turnOn(*token, now));
    }
}

}  // namespace composition
