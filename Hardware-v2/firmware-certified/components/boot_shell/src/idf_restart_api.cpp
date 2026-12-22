// uses-cert: stamp-file GOLD EB4C-B2FC-2CDE-8811
/// @file
/// ESP-IDF forwarder of the restart seam. The delay runs in the calling task:
/// a caller that still has a reply to send goes through DeferredRestart.

#include "boot_shell/idf_restart_api.hpp"

#include <cstdint>

#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace boot_shell {

// uses-cert: stamp GOLD 5AF7-D6F2-827A-6AE9
void IdfRestartApi::restartAfter(core::Delay<core::ms> delay)
{
    vTaskDelay(pdMS_TO_TICKS(delay.value()));
    esp_restart();
}

}  // namespace boot_shell
