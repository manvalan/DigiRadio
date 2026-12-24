// uses-cert: stamp-file GOLD 9F33-0608-B231-70B2
/// @file
/// The temperature sensor of the ESP32 die, through the ESP-IDF driver. It
/// stands in for the cell, which has no sensor of its own
/// (batteria/02-analisi-piano.md, 2.f).
#pragma once

#include <optional>

#include "driver/temperature_sensor.h"
#include "platform/platform_error.hpp"
#include "power/charge_temperature.hpp"

namespace power_shell {

/// Installs and enables the die sensor over the range of
/// power_shell_constants.hpp. Driver when the ESP-IDF refuses either step;
/// nothing stays installed then.
[[nodiscard]] platform::PlatformResult<temperature_sensor_handle_t>
openDieSensor() noexcept;

/// Reads the die sensor that openDieSensor() opened. Without a sensor every
/// read gives nothing, which never holds the charge.
// uses-cert: stamp GOLD 29B4-F9DF-3F12-0924
class IdfCoreTemperature final : public power::ICoreTemperature {
public:
    /// Takes the open sensor, or nullptr when it could not be opened. The
    /// sensor stays enabled for the life of the program.
    // uses-cert: stamp GOLD BC0A-5991-F4AA-BC6F
    explicit IdfCoreTemperature(temperature_sensor_handle_t sensor) noexcept
        : sensor_{sensor}
    {
    }

    /// The die temperature, rounded to the degree; nothing without a sensor
    /// or when the driver refuses the read.
    [[nodiscard]] std::optional<power::DieTemperature> read() override;

private:
    temperature_sensor_handle_t sensor_;
};

}  // namespace power_shell
