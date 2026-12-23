// uses-cert: stamp-file GOLD 021E-4A25-495F-B5C2
/// @file
/// The long worker: one slot, filled by submit and emptied by the task.

#include "net_shell/long_worker_task.hpp"

#include "boot_shell/deferred_exchange.hpp"
#include "net_shell/long_task_constants.hpp"

namespace net_shell {

// uses-cert: stamp GOLD 9360-BB35-7B58-7A37
LongWorkerTask::LongWorkerTask(boot_shell::IEspTaskApi& tasks,
                               IWorkSignal& signal,
                               const boot::IRunCondition& run) noexcept
    : tasks_(tasks), signal_(signal), run_(run)
{
}

// uses-cert: stamp GOLD DA68-6347-F1B8-241B
std::expected<void, boot::BootError> LongWorkerTask::start()
{
    const boot_shell::TaskSpec spec{&LongWorkerTask::entry, this,
                                    kLongTaskName, kLongTaskStackBytes,
                                    kLongTaskPriority};
    if (!tasks_.createTask(spec)) {
        return std::unexpected(boot::BootError::TaskStartFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 453E-3C68-7C9B-4A1C
std::expected<void, api::PortFailure> LongWorkerTask::submit(
    const LongWork& work)
{
    return fill(Pending{work});
}

// uses-cert: stamp GOLD 66B0-00A6-B432-DC2C
std::expected<void, api::PortFailure> LongWorkerTask::submitJob(
    IBackgroundJob& job)
{
    return fill(Pending{&job});
}

// uses-cert: stamp GOLD C541-B41F-51CA-7DF2
std::expected<void, api::PortFailure> LongWorkerTask::fill(
    const Pending& work)
{
    if (busy_.exchange(true, std::memory_order_acq_rel)) {
        return std::unexpected(api::PortFailure::Busy);
    }
    pending_.emplace(work);
    signal_.raise();
    return {};
}

// uses-cert: stamp GOLD C269-1437-28CD-69DD
void LongWorkerTask::run()
{
    while (run_.keepRunning()) {
        signal_.wait();
        completePending();
    }
}

// uses-cert: stamp GOLD 6661-81C7-3A96-6380
void LongWorkerTask::entry(void* context)
{
    auto* worker = static_cast<LongWorkerTask*>(context);
    worker->run();
    worker->tasks_.suspendCurrent();
}

// uses-cert: stamp GOLD D2ED-A672-2F30-1285
void LongWorkerTask::completePending()
{
    if (!pending_) {
        return;
    }
    const Pending work = *pending_;
    pending_.reset();
    std::visit([this](const auto& item) { perform(item); }, work);
}

/// The slot is freed before the answer is sent, so that a client that has
/// the answer can at once ask for the next operation.
// uses-cert: stamp GOLD 9B5F-09DF-ECDB-C5FC
void LongWorkerTask::perform(const LongWork& work)
{
    const boot::HttpResponse answer = work.endpoint.complete(work.request);
    busy_.store(false, std::memory_order_release);
    boot_shell::replyAndRelease(work.exchange, answer);
}

// uses-cert: stamp GOLD 90D4-9699-1913-36B5
void LongWorkerTask::perform(IBackgroundJob* job)
{
    job->run();
    busy_.store(false, std::memory_order_release);
}

}  // namespace net_shell
