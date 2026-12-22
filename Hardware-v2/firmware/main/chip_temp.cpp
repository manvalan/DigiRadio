/**
 * @file    chip_temp.cpp
 * @brief   See chip_temp.hpp. Read only: no register of any chip is written.
 */
#include "chip_temp.hpp"

#include "driver/temperature_sensor.h"
#include "power_monitor.hpp"

#include <cstdio>
#include <mutex>

namespace chip_temp {
namespace {

/** IDF range with the best accuracy that still covers a closed case. */
constexpr int kRangeMinC = -10;
constexpr int kRangeMaxC = 80;

std::mutex gLock;
temperature_sensor_handle_t gSensor = nullptr;

/** Installed and enabled once, on first use; stays on (a few uA). */
[[nodiscard]] bool ensureSensor()
{
    if (gSensor != nullptr) {
        return true;
    }
    temperature_sensor_config_t cfg = TEMPERATURE_SENSOR_CONFIG_DEFAULT(kRangeMinC, kRangeMaxC);
    if (temperature_sensor_install(&cfg, &gSensor) != ESP_OK) {
        gSensor = nullptr;
        return false;
    }
    if (temperature_sensor_enable(gSensor) != ESP_OK) {
        (void)temperature_sensor_uninstall(gSensor);
        gSensor = nullptr;
        return false;
    }
    return true;
}

} // namespace

std::string snapshot(const char* when)
{
    const std::lock_guard<std::mutex> guard(gLock);
    float celsius = 0.0F;
    const bool esp = ensureSensor() && temperature_sensor_get_celsius(gSensor, &celsius) == ESP_OK;
    const int therm = power_monitor::chargerThermalRegulation();
    const char* bq = therm < 0 ? "non letto" : (therm == 1 ? "SI (troppo caldo)" : "no");
    char line[128];
    if (esp) {
        std::snprintf(line, sizeof(line),
                      "temperatura [%s]: ESP32 %.1f C (silicio); BQ25896 in regolazione termica: %s\n",
                      when, celsius, bq);
    } else {
        std::snprintf(line, sizeof(line),
                      "temperatura [%s]: ESP32 non letta; BQ25896 in regolazione termica: %s\n",
                      when, bq);
    }
    return line;
}

} // namespace chip_temp
