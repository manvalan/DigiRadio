// uses-cert: stamp-file GOLD D87F-FF66-8901-43A1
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

// uses-cert: stamp GOLD DD90-4B0F-B6A5-1FB9
PowerSide::PowerSide(const PowerParts& parts,
                     const commands::CommandDispatcher& dispatcher) noexcept
    : parts_{parts}, dispatcher_{dispatcher}, late_{parts.preference}
{
}

// uses-cert: stamp GOLD 31B0-0E24-0737-C838
void PowerSide::start(const StartFacts& facts)
{
    runtime_.emplace(parts_, latch_, facts);
    late_.attach(runtime_->control);
}

// uses-cert: stamp GOLD DF40-5425-8A0F-C71D
platform::PlatformStatus PowerSide::markBootComplete(
    core::Instant<core::ms> now)
{
    if (!runtime_) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return runtime_->autoPolicy.markBootComplete(now);
}

// uses-cert: stamp GOLD 41F3-44FB-EC85-FEDC
power::IAnalogControl& PowerSide::control() noexcept
{
    return late_;
}

// uses-cert: stamp GOLD 70B5-A721-9DC7-1DAE
void PowerSide::tick(core::Instant<core::ms> now)
{
    if (!runtime_) {
        return;
    }
    static_cast<void>(runtime_->monitor.poll(
        static_cast<std::uint32_t>(now.fromOrigin().value())));
    applyBootPreset(now);
}

// uses-cert: stamp GOLD 5920-B04D-5EB6-0020
void PowerSide::applyBootPreset(core::Instant<core::ms> now)
{
    const auto token = dispatcher_.presetToken(
        runtime_->autoPolicy, commands::PresetReason::Boot, now);
    if (token) {
        static_cast<void>(runtime_->control.turnOn(*token, now));
    }
}

}  // namespace composition
