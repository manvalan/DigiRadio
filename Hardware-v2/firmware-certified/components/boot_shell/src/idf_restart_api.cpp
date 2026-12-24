// uses-cert: stamp-file GOLD 669A-4E06-4264-17EB
/// @file
/// ESP-IDF forwarder of the restart seam. The delay runs in the calling task:
/// a caller that still has a reply to send goes through DeferredRestart.

#include "boot_shell/idf_restart_api.hpp"

#include <cstdint>

#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace boot_shell {

// uses-cert: stamp GOLD 5FBC-6CEB-D6AD-08CC
void IdfRestartApi::restartAfter(core::Delay<core::ms> delay)
{
    vTaskDelay(pdMS_TO_TICKS(delay.value()));
    esp_restart();
}

}  // namespace boot_shell
