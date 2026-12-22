// uses-cert: stamp-file GOLD 7B7A-FA09-FA4D-3D53
/// @file
/// FreeRTOS forwarder of the pinned task seam.

#include "dsp_shell/pinned_task_api.hpp"

#include "boot_shell/esp_result.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace dsp_shell {

// uses-cert: stamp GOLD 62FE-CFC1-A575-6871
boot_shell::EspResult<void> PinnedTaskApi::createTask(
    const boot_shell::TaskSpec& spec)
{
    return boot_shell::statusOfFreeRtos(xTaskCreatePinnedToCore(
        spec.entry, spec.name, spec.stackWords, spec.context, spec.priority,
        nullptr, cpu_.value().value()));
}

// uses-cert: stamp GOLD 9045-0F8F-1F2E-B572
void PinnedTaskApi::suspendCurrent()
{
    vTaskSuspend(nullptr);
}

}  // namespace dsp_shell
