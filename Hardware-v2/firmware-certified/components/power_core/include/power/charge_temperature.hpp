// uses-cert: stamp-file GOLD 927B-56E3-1886-9D1B
/// @file
/// The temperature rule of the charge: the board has no sensor on the cell,
/// so the die of the ESP32 stands in for it (batteria/02-analisi-piano.md,
/// 2.f). The die is warmer than the air around the cell, so the hot limit
/// stops the charge early; the cold limit keeps a wide margin. The rule only
/// ever holds the charge: it never shuts anything down.
#pragma once

#include <cstdint>
#include <optional>

#include "core/point.hpp"

namespace power {

/// What the temperature says about the charge.
enum class TemperatureVerdict : std::uint8_t {
    /// No reading: the charge is not held for it.
    Unknown,
    /// Within the window.
    Allowed,
    /// Below the window: the charge is held.
    TooCold,
    /// Above the window: the charge is held.
    TooHot,
};

/// A reading of the die of the ESP32.
using DieTemperature = core::Temperature<core::degC>;

/// The last reading of the die and what the rule made of it.
// uses-cert: stamp GOLD 72A5-74E4-2205-D23A
struct DieNote {
    /// The reading; nothing when the sensor gave none.
    std::optional<DieTemperature> reading{};
    /// The verdict of the rule.
    TemperatureVerdict verdict{TemperatureVerdict::Unknown};
};

/// Gives the temperature of the die of the ESP32.
// uses-cert: stamp GOLD A448-290C-E9E1-6E7D
class ICoreTemperature {
public:
    /// Lets the concrete sensor release its resources.
    virtual ~ICoreTemperature() = default;

    /// The temperature now; nothing when the sensor cannot be read.
    [[nodiscard]] virtual std::optional<DieTemperature> read() = 0;
};

/// The window with its hysteresis: once out, a reading must come back past
/// the resume limit before the charge is allowed again.
// uses-cert: stamp GOLD DB92-49BB-C1D6-2FEF
class ChargeTemperatureRule {
public:
    /// Takes one reading; verdict() gives what it leaves.
    void observe(const std::optional<DieTemperature>& reading) noexcept;

    /// The verdict of the last reading.
    [[nodiscard]] TemperatureVerdict verdict() const noexcept;

private:
    /// The verdict of a reading, given the verdict before it.
    [[nodiscard]] TemperatureVerdict next(DieTemperature reading)
        const noexcept;

    TemperatureVerdict last_{TemperatureVerdict::Unknown};
};

}  // namespace power
