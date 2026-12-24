// uses-cert: stamp-file GOLD 5A37-0422-202E-2C9D
/// @file
/// Time to empty or to full, from the charge and the rate of the gauge.
#pragma once

#include <cstdint>
#include <optional>

#include "core/quantity.hpp"
#include "power/charger_measurements.hpp"
#include "power/max17048.hpp"

namespace power {

/// What the time counts down to.
enum class RuntimeKind : std::uint8_t {
    /// The cut charge of the low battery, on the battery alone.
    ToEmpty,
    /// A full cell, while the input charges it.
    ToFull,
};

/// One estimate of the time left.
// uses-cert: stamp GOLD 92BB-40AF-64B8-88F0
struct BatteryRuntime {
    /// What it counts down to.
    RuntimeKind kind;
    /// Time left, rounded down to the second.
    core::Delay<core::s> left;
};

/// The estimate, or nothing when there is none worth giving: no rate, a
/// rate below kRuntimeMinRateSteps, a rate against the input (charging
/// without input, discharging with it), or more than kRuntimeLongest.
[[nodiscard]] std::optional<BatteryRuntime> batteryRuntime(
    const BatteryLevel& level, std::optional<VbusPresence> input) noexcept;

}  // namespace power
