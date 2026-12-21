// uses-cert: stamp-file GOLD 47B2-6C4C-8B37-C169
/// @file
/// ESP-IDF implementation of the task seam. Compiled for the target only.
#pragma once

#include "boot_shell/esp_task_api.hpp"

namespace boot_shell {

/// Forwards the task calls to FreeRTOS through ESP-IDF.
// uses-cert: stamp GOLD B2B0-3444-DCE4-C11A
class IdfTaskApi final : public IEspTaskApi {
public:
    /// Starts a task described by the spec.
    [[nodiscard]] EspResult<void> createTask(const TaskSpec& spec) override;

    /// Suspends the calling task.
    void suspendCurrent() override;
};

}  // namespace boot_shell
