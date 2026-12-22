// uses-cert: stamp-file GOLD 7757-B97D-DE02-6D36
/// @file
/// ESP-IDF forwarder of the restart seam. The delay runs in the calling task,
/// so the caller must have sent its reply before it asks for a restart.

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
