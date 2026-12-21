// uses-cert: stamp-file GOLD CE59-2E6B-AF15-2374
/// @file
/// ESP-IDF forwarder of the task seam.

#include "boot_shell/idf_task_api.hpp"

#include "boot_shell/esp_result.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace boot_shell {

// uses-cert: stamp GOLD 85DE-6BB1-41EF-7C9D
EspResult<void> IdfTaskApi::createTask(const TaskSpec& spec)
{
    return statusOfFreeRtos(xTaskCreate(spec.entry, spec.name,
                                        spec.stackWords, spec.context,
                                        spec.priority, nullptr));
}

// uses-cert: stamp GOLD 2643-2519-9A9A-BF4D
void IdfTaskApi::suspendCurrent()
{
    vTaskSuspend(nullptr);
}

}  // namespace boot_shell
