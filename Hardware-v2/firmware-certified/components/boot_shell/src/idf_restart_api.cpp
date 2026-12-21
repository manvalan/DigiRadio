// uses-cert: stamp-file GOLD 96FB-66F9-A41C-8EF1
/// @file
/// ESP-IDF forwarder of the restart seam. The delay runs in the calling task,
/// so the caller must have sent its reply before it asks for a restart.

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
