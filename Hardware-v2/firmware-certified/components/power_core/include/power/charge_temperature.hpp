// uses-cert: stamp-file GOLD 3767-954A-179D-163E
/// @file
/// The temperature rule of the charge: the board has no sensor on the cell,
/// so the die of the ESP32 stands in for it (batteria/02-analisi-piano.md,
/// 2.f). The hot limit assumes a die warmer than the air around the cell.
/// The sensor is not measured yet, so the rule is a coarse guard; limits
/// and sources are in temperature_constants.hpp. The rule only ever holds
/// the charge: it never shuts anything down.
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
// uses-cert: stamp GOLD 5C53-F52B-9EF9-715C
class ChargeTemperatureRule {
public:
    /// Takes one reading; verdict() gives what it leaves. A missing reading
    /// keeps the verdict as it was, Unknown before the first one.
    void observe(const std::optional<DieTemperature>& reading) noexcept;

    /// The verdict of the last reading.
    [[nodiscard]] TemperatureVerdict verdict() const noexcept;

private:
    /// The verdict of a reading, given the verdict before it.
    [[nodiscard]] TemperatureVerdict next(DieTemperature reading)
        const noexcept;

    TemperatureVerdict last_{TemperatureVerdict::Unknown};
};

/// Reads the die at most once every kPowerPoll, the period of the power
/// round, and keeps the last reading with the verdict of the rule.
// uses-cert: stamp GOLD 7385-22B6-9064-3894
class DieWatch {
public:
    /// Reads the sensor when a period has passed since the last read; a
    /// clock that went back counts as due.
    void poll(ICoreTemperature& sensor, core::Instant<core::ms> now);

    /// The last reading and the verdict it left.
    [[nodiscard]] DieNote note() const noexcept;

private:
    /// True before the first read and once a period has passed.
    [[nodiscard]] bool due(core::Instant<core::ms> now) const noexcept;

    ChargeTemperatureRule rule_;
    std::optional<DieTemperature> reading_{};
    std::optional<core::Instant<core::ms>> lastRead_{};
};

}  // namespace power
