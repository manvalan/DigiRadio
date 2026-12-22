// uses-cert: stamp-file GOLD 9254-8971-2674-ED5D
/// @file
/// Restart that is only programmed by the caller and runs in its own task.
#pragma once

#include <atomic>
#include <cstdint>

#include "boot_shell/esp_restart_api.hpp"
#include "boot_shell/esp_task_api.hpp"
#include "core/quantity.hpp"

namespace boot_shell {

/// What has been done about a restart.
enum class RestartState : std::uint8_t {
    /// Nobody has asked for a restart.
    Idle,
    /// The restart task has been asked for and the caller went on.
    Scheduled,
    /// The restart task could not start: the restart ran in the caller.
    Immediate,
};

/// Programs the restart of the blocking seam in a task of its own, so that
/// the caller returns and can send its reply. A dedicated task, not an
/// esp_timer callback: the restart runs shutdown handlers that may block,
/// which a timer callback must not do.
// uses-cert: stamp GOLD E032-BE87-61B8-CFDC
class DeferredRestart final : public IEspRestartApi {
public:
    /// Works through the task seam and the blocking restart seam, which must
    /// outlive this object, as must this object the task it starts.
    DeferredRestart(IEspTaskApi& tasks, IEspRestartApi& chip) noexcept;

    /// Returns at once; the board reboots once the delay has passed. Only
    /// the first request counts. When the task cannot start, the board
    /// reboots at once from the calling task, so the reply is lost but the
    /// restart is not.
    void restartAfter(core::Delay<core::ms> delay) override;

    /// What has been done about a restart so far.
    [[nodiscard]] RestartState state() const noexcept;

private:
    static void entry(void* context);
    [[nodiscard]] TaskSpec spec() noexcept;

    IEspTaskApi& tasks_;
    IEspRestartApi& chip_;
    std::atomic<RestartState> state_{RestartState::Idle};
    core::Delay<core::ms> delay_{0};
};

}  // namespace boot_shell
