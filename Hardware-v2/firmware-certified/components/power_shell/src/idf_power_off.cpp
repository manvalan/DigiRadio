// uses-cert: stamp-file GOLD 6159-F6F4-BEE3-3886
/// @file
/// The deep sleep of the ESP32 that ends a shutdown.
#include "power_shell/idf_power_off.hpp"

#include <cstdint>

#include "esp_sleep.h"

namespace power_shell {

// uses-cert: stamp GOLD 0CAB-943F-69E8-3D91
void IdfPowerOff::sleepFor(core::Delay<core::s> span)
{
    const auto micros = core::convertTo<core::us>(span);
    static_cast<void>(
        esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL));
    static_cast<void>(esp_sleep_enable_timer_wakeup(
        static_cast<std::uint64_t>(micros.value())));
    esp_deep_sleep_start();
}

}  // namespace power_shell
