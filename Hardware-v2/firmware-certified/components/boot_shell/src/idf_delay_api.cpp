// uses-cert: stamp-file GOLD 5D72-90F7-F842-44F6
/// @file
/// ESP-IDF forwarder of the delay seam.

#include "boot_shell/idf_delay_api.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace boot_shell {

// uses-cert: stamp GOLD 7E35-C79F-241F-9213
void IdfDelayApi::delayMs(std::uint32_t milliseconds)
{
    vTaskDelay(pdMS_TO_TICKS(milliseconds));
}

}  // namespace boot_shell
