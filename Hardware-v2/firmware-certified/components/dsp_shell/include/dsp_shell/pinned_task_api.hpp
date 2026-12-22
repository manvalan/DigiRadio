// uses-cert: stamp-file GOLD 5319-B899-553C-FF68
/// @file
/// Task seam that creates the task on one core. Compiled for the target only.
#pragma once

#include "boot_shell/esp_task_api.hpp"
#include "core/id_ranges.hpp"

namespace dsp_shell {

/// Like boot_shell::IdfTaskApi, with the task bound to the given core.
// uses-cert: stamp GOLD 4DA1-25B0-18E9-BAD7
class PinnedTaskApi final : public boot_shell::IEspTaskApi {
public:
    /// Every task started through this object runs on that core.
    // uses-cert: stamp GOLD 2130-82CF-659A-922B
    explicit PinnedTaskApi(core::CpuCore cpu) noexcept : cpu_(cpu) {}

    /// Starts a task described by the spec; its stack is in bytes.
    [[nodiscard]] boot_shell::EspResult<void> createTask(
        const boot_shell::TaskSpec& spec) override;

    /// Suspends the calling task.
    void suspendCurrent() override;

private:
    core::CpuCore cpu_;
};

}  // namespace dsp_shell
