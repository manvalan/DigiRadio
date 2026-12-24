// uses-cert: stamp-file GOLD FD8F-E3B5-58EA-9F08
/// @file
/// The long worker: a task with one slot of work.
#pragma once

#include <atomic>
#include <expected>
#include <optional>
#include <variant>

#include "boot/boot_error.hpp"
#include "boot/run_condition.hpp"
#include "boot_shell/esp_task_api.hpp"
#include "net_shell/background_job.hpp"
#include "net_shell/long_worker.hpp"
#include "net_shell/work_signal.hpp"

namespace net_shell {

/// Completes the submitted works on its own task. It does not beat a
/// heartbeat: one work may rightly last longer than the heartbeat timeout.
// uses-cert: stamp GOLD 5DC9-300D-706B-24D4
class LongWorkerTask final : public ILongWorker, public IJobSlot {
public:
    /// Uses the seams and the stop condition, which must outlive the worker.
    LongWorkerTask(boot_shell::IEspTaskApi& tasks, IWorkSignal& signal,
                   const boot::IRunCondition& run) noexcept;

    /// Creates the task.
    [[nodiscard]] std::expected<void, boot::BootError> start();

    /// Fills the slot and wakes the task; Busy while a work is not done.
    [[nodiscard]] std::expected<void, api::PortFailure> submit(
        const LongWork& work) override;

    /// The same slot, for a job that answers nobody.
    [[nodiscard]] std::expected<void, api::PortFailure> submitJob(
        IBackgroundJob& job) override;

    /// Completes works until the stop condition asks to stop. To stop it,
    /// change the condition and raise the signal.
    void run();

private:
    /// What the slot holds: a long route to answer, or a job.
    using Pending = std::variant<LongWork, IBackgroundJob*>;

    /// Entry point the system calls with this worker as the context.
    static void entry(void* context);

    /// Completes the work in the slot, when there is one.
    void completePending();

    /// Takes the slot, or answers Busy.
    [[nodiscard]] std::expected<void, api::PortFailure> fill(
        const Pending& work);

    /// Completes a long route and answers it.
    void perform(const LongWork& work);

    /// Runs a job.
    void perform(IBackgroundJob* job);

    boot_shell::IEspTaskApi& tasks_;
    IWorkSignal& signal_;
    const boot::IRunCondition& run_;
    /// Written by fill while not busy, taken by the task after the signal.
    std::optional<Pending> pending_;
    /// Held from fill until the operation of the work has returned.
    std::atomic<bool> busy_ = false;
};

}  // namespace net_shell
