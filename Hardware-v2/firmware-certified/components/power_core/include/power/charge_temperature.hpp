// uses-cert: stamp-file GOLD FD12-2B25-BC60-311A
/// @file
/// The temperature rule of the charge: the board has no sensor on the cell,
/// so the die of the ESP32 stands in for it (batteria/02-analisi-piano.md,
/// 2.f). The hot limit allows for a sensor that reads low. The sensor is
/// not calibrated, so the rule is a coarse guard; limits and sources are in
/// temperature_constants.hpp. The rule only ever holds
/// the charge: it never shuts anything down.
#pragma once

#include <cstdint>
#include <optional>

#include "core/point.hpp"
#include "power/die_calibration.hpp"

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
// uses-cert: stamp GOLD C710-3AA3-FBBB-A60D
struct DieNote {
    /// The reading; nothing when the sensor gave none.
    std::optional<DieTemperature> reading{};
    /// The verdict of the rule.
    TemperatureVerdict verdict{TemperatureVerdict::Unknown};
    /// The factory calibration read at the start.
    DieCalibration calibration{};
    /// The reading less the offset; only with a reading and a calibration
    /// Read. Shown beside the reading: the rule does not use it.
    std::optional<core::Temperature<core::ddegC>> corrected{};
};

/// Gives the temperature of the die of the ESP32.
// uses-cert: stamp GOLD 1AA9-E0A5-20FC-810B
class ICoreTemperature {
public:
    /// Lets the concrete sensor release its resources.
    virtual ~ICoreTemperature() = default;

    /// The temperature now; nothing when the sensor cannot be read.
    [[nodiscard]] virtual std::optional<DieTemperature> read() = 0;
};

/// The window with its hysteresis: once out, a reading must come back past
/// the resume limit before the charge is allowed again.
// uses-cert: stamp GOLD A20F-316A-12B2-5664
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
// uses-cert: stamp GOLD D99F-33AF-CE85-71CB
class DieWatch {
public:
    /// Reads the sensor when a period has passed since the last read; a
    /// clock that went back counts as due.
    void poll(ICoreTemperature& sensor, core::Instant<core::ms> now);

    /// The last reading and the verdict it left.
    [[nodiscard]] DieNote note() const noexcept;

    /// Keeps the calibration read once at the start. The rule of the charge
    /// still takes the raw reading (taratura-temperatura-chip.md, 8.2).
    void calibrate(const DieCalibration& found) noexcept;

private:
    /// The last reading less the offset, when both are there. Less, as
    /// ESP-IDF v6.1.1 does it: "result = tsens_raw - (float)s_deltaT / 10.0"
    /// (components/esp_driver_tsens/src/temperature_sensor.c, line 287).
    /// The reading is in whole degrees, so the result carries its +-0.5 C.
    [[nodiscard]] std::optional<core::Temperature<core::ddegC>> corrected()
        const noexcept;

    /// True before the first read and once a period has passed.
    [[nodiscard]] bool due(core::Instant<core::ms> now) const noexcept;

    ChargeTemperatureRule rule_;
    std::optional<DieTemperature> reading_{};
    std::optional<core::Instant<core::ms>> lastRead_{};
    DieCalibration calibration_{};
};

}  // namespace power
