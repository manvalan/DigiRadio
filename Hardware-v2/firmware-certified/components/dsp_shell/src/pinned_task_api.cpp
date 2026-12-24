// uses-cert: stamp-file GOLD EFED-D71D-22C8-988D
/// @file
/// FreeRTOS forwarder of the pinned task seam.

#include "dsp_shell/pinned_task_api.hpp"

#include "boot_shell/esp_result.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace dsp_shell {

// uses-cert: stamp GOLD 339E-CFDA-F549-4FA5
boot_shell::EspResult<void> PinnedTaskApi::createTask(
    const boot_shell::TaskSpec& spec)
{
    return boot_shell::statusOfFreeRtos(xTaskCreatePinnedToCore(
        spec.entry, spec.name, spec.stackWords, spec.context, spec.priority,
        nullptr, cpu_.value().value()));
}

// uses-cert: stamp GOLD 15CA-6781-EE61-8893
void PinnedTaskApi::suspendCurrent()
{
    vTaskSuspend(nullptr);
}

}  // namespace dsp_shell
