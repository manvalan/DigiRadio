// uses-cert: stamp-file GOLD FA24-81B3-2158-16A9
/// @file
/// ESP-IDF forwarder of the delay seam.

#include "boot_shell/idf_delay_api.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace boot_shell {

// uses-cert: stamp GOLD DCEA-8464-F2A0-39CB
void IdfDelayApi::delay(core::Delay<core::ms> duration)
{
    vTaskDelay(pdMS_TO_TICKS(duration.value()));
}

}  // namespace boot_shell
