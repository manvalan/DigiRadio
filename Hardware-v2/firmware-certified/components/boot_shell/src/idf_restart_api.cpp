// uses-cert: stamp-file GOLD C8AC-D38A-4B3B-9497
/// @file
/// ESP-IDF forwarder of the restart seam. The delay runs in the calling task:
/// a caller that still has a reply to send goes through DeferredRestart.

#include "boot_shell/idf_restart_api.hpp"

#include <cstdint>

#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace boot_shell {

// uses-cert: stamp GOLD 934C-761C-9D16-7AC5
void IdfRestartApi::restartAfter(std::uint32_t delayMs)
{
    vTaskDelay(pdMS_TO_TICKS(delayMs));
    esp_restart();
}

}  // namespace boot_shell
