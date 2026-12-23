// uses-cert: stamp-file GOLD A8CC-628E-AF6E-DEBA
/// @file
/// The charge keeper, the power monitor and the analog control, built once
/// the start knows how the charger start-up ended.

#include "composition/power_side.hpp"

#include <cstdint>
#include <expected>

namespace composition {

// uses-cert: stamp GOLD BEBD-3915-6430-BE8F
PowerRuntime::PowerRuntime(const PowerParts& parts,
                           power::BootPresetLatch& latch,
                           const StartFacts& facts) noexcept
    : keeper(power::ChargeKeeperParts{.charger = parts.charger,
                                      .fitment = parts.fitment,
                                      .safety = facts.charge}),
      monitor(parts.charger, parts.gauge, parts.alert, keeper),
      control(parts.gate, facts.charge,
              power::PresetSources{.preference = parts.preference,
                                   .latch = latch}),
      autoPolicy(power::AnalogAutoParts{.preference = parts.preference,
                                        .charge = facts.charge,
                                        .gate = parts.gate,
                                        .guard = facts.guard,
                                        .preset = latch})
{
    monitor.observe(facts.observers);
}

// uses-cert: stamp GOLD 75AC-28C8-91DD-D17C
PowerSide::PowerSide(const PowerParts& parts,
                     const commands::CommandDispatcher& dispatcher) noexcept
    : parts_{parts}, dispatcher_{dispatcher}, late_{parts.preference}
{
}

// uses-cert: stamp GOLD 6C8B-B56D-E2DE-DF62
void PowerSide::start(const StartFacts& facts)
{
    runtime_.emplace(parts_, latch_, facts);
    late_.attach(runtime_->control);
}

// uses-cert: stamp GOLD 19E5-1B4C-CF89-17F2
const power::IPowerSnapshotSource& PowerSide::snapshots() const noexcept
{
    return parts_.snapshot;
}

// uses-cert: stamp GOLD CC14-D396-1F04-9CA7
platform::PlatformStatus PowerSide::markBootComplete(
    core::Instant<core::ms> now)
{
    if (!runtime_) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return runtime_->autoPolicy.markBootComplete(now);
}

// uses-cert: stamp GOLD F136-5747-848A-9226
power::IAnalogControl& PowerSide::control() noexcept
{
    return late_;
}

// uses-cert: stamp GOLD 5680-C8CF-9660-724C
void PowerSide::tick(core::Instant<core::ms> now)
{
    if (!runtime_) {
        return;
    }
    static_cast<void>(runtime_->monitor.poll(
        static_cast<std::uint32_t>(now.fromOrigin().value())));
    parts_.snapshot.publish({.status = runtime_->monitor.last(),
                             .charge = runtime_->keeper.decision()});
    applyBootPreset(now);
}

// uses-cert: stamp GOLD 463C-5F9E-8D57-1F85
void PowerSide::applyBootPreset(core::Instant<core::ms> now)
{
    const auto token = dispatcher_.presetToken(
        runtime_->autoPolicy, commands::PresetReason::Boot, now);
    if (token) {
        static_cast<void>(runtime_->control.turnOn(*token, now));
    }
}

}  // namespace composition
