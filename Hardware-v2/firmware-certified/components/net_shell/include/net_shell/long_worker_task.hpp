// uses-cert: stamp-file GOLD 9E34-10A1-CC49-0927
/// @file
/// The long worker: a task with one slot of work.
#pragma once

#include <atomic>
#include <expected>
#include <optional>

#include "boot/boot_error.hpp"
#include "boot/run_condition.hpp"
#include "boot_shell/esp_task_api.hpp"
#include "net_shell/long_worker.hpp"
#include "net_shell/work_signal.hpp"

namespace net_shell {

/// Completes the submitted works on its own task. It does not beat a
/// heartbeat: one work may rightly last longer than the heartbeat timeout.
// uses-cert: stamp GOLD 867D-BB23-D0EA-3446
class LongWorkerTask final : public ILongWorker {
public:
    /// Uses the seams and the stop condition, which must outlive the worker.
    LongWorkerTask(boot_shell::IEspTaskApi& tasks, IWorkSignal& signal,
                   const boot::IRunCondition& run) noexcept;

    /// Creates the task.
    [[nodiscard]] std::expected<void, boot::BootError> start();

    /// Fills the slot and wakes the task; Busy while a work is not done.
    [[nodiscard]] std::expected<void, api::PortFailure> submit(
        const LongWork& work) override;

    /// Completes works until the stop condition asks to stop. To stop it,
    /// change the condition and raise the signal.
    void run();

private:
    /// Entry point the system calls with this worker as the context.
    static void entry(void* context);

    /// Completes the work in the slot, when there is one.
    void completePending();

    boot_shell::IEspTaskApi& tasks_;
    IWorkSignal& signal_;
    const boot::IRunCondition& run_;
    /// Written by submit while not busy, taken by the task after the signal.
    std::optional<LongWork> pending_;
    /// Held from submit until the operation of the work has returned.
    std::atomic<bool> busy_ = false;
};

}  // namespace net_shell
