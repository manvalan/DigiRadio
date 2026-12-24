// uses-cert: stamp-file GOLD B46B-CD0B-C036-25BA
/// @file
/// ESP-IDF implementation of the task seam. Compiled for the target only.
#pragma once

#include "boot_shell/esp_task_api.hpp"

namespace boot_shell {

/// Forwards the task calls to FreeRTOS through ESP-IDF.
// uses-cert: stamp GOLD 7EAB-E42B-A1DC-7CF3
class IdfTaskApi final : public IEspTaskApi {
public:
    /// Starts a task described by the spec.
    [[nodiscard]] EspResult<void> createTask(const TaskSpec& spec) override;

    /// Suspends the calling task.
    void suspendCurrent() override;
};

}  // namespace boot_shell
