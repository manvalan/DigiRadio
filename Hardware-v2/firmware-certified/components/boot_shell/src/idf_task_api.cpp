// uses-cert: stamp-file GOLD 35E1-40A4-0D3A-81A4
/// @file
/// ESP-IDF forwarder of the task seam.

#include "boot_shell/idf_task_api.hpp"

#include "boot_shell/esp_result.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace boot_shell {

// uses-cert: stamp GOLD E2C3-2F96-6FDF-B026
EspResult<void> IdfTaskApi::createTask(const TaskSpec& spec)
{
    return statusOfFreeRtos(xTaskCreate(spec.entry, spec.name,
                                        spec.stackWords, spec.context,
                                        spec.priority, nullptr));
}

// uses-cert: stamp GOLD CBB8-A609-4AB4-B41B
void IdfTaskApi::suspendCurrent()
{
    vTaskSuspend(nullptr);
}

}  // namespace boot_shell
