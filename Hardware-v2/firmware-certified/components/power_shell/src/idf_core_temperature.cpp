// uses-cert: stamp-file GOLD A611-486B-CF7D-6B9C
/// @file
/// The die sensor of the ESP32 through the ESP-IDF driver.

#include "power_shell/idf_core_temperature.hpp"

#include <cmath>
#include <expected>

#include "power_shell/power_shell_constants.hpp"

namespace power_shell {

platform::PlatformResult<temperature_sensor_handle_t>
// uses-cert: stamp GOLD 187F-B1C7-DF70-A1FB
openDieSensor() noexcept
{
    const temperature_sensor_config_t config =
        TEMPERATURE_SENSOR_CONFIG_DEFAULT(kDieRangeMin, kDieRangeMax);
    temperature_sensor_handle_t sensor = nullptr;
    if (temperature_sensor_install(&config, &sensor) != ESP_OK) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    if (temperature_sensor_enable(sensor) != ESP_OK) {
        // The sensor is useless disabled; release it so nothing leaks.
        static_cast<void>(temperature_sensor_uninstall(sensor));
        return std::unexpected(platform::PlatformError::Driver);
    }
    return sensor;
}

// uses-cert: stamp GOLD B648-DA35-3A41-C0AD
std::optional<power::DieTemperature> IdfCoreTemperature::read()
{
    float celsius = 0;
    if (sensor_ == nullptr ||
        temperature_sensor_get_celsius(sensor_, &celsius) != ESP_OK) {
        return std::nullopt;
    }
    return power::DieTemperature{core::TemperatureInterval<core::degC>{
        static_cast<core::degC::Rep>(std::lround(celsius))}};
}

}  // namespace power_shell
