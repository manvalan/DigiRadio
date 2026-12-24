// uses-cert: stamp-file GOLD FD93-55D5-757D-DCBB
/// @file
/// ESP-IDF forwarder of the delay seam.

#include "boot_shell/idf_delay_api.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace boot_shell {

// uses-cert: stamp GOLD 35C9-8C5B-6855-F8C2
void IdfDelayApi::delay(core::Delay<core::ms> duration)
{
    vTaskDelay(pdMS_TO_TICKS(duration.value()));
}

}  // namespace boot_shell
