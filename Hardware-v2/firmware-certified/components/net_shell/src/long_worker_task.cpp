// uses-cert: stamp-file GOLD 5F1F-B62A-1AAE-9EF2
/// @file
/// The long worker: one slot, filled by submit and emptied by the task.

#include "net_shell/long_worker_task.hpp"

#include "boot_shell/deferred_exchange.hpp"
#include "net_shell/long_task_constants.hpp"

namespace net_shell {

// uses-cert: stamp GOLD B518-7E58-06E8-CC9A
LongWorkerTask::LongWorkerTask(boot_shell::IEspTaskApi& tasks,
                               IWorkSignal& signal,
                               const boot::IRunCondition& run) noexcept
    : tasks_(tasks), signal_(signal), run_(run)
{
}

// uses-cert: stamp GOLD AEB8-4ED6-BABC-838F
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

// uses-cert: stamp GOLD B87B-4DFA-08AF-0662
std::expected<void, api::PortFailure> LongWorkerTask::submit(
    const LongWork& work)
{
    return fill(Pending{work});
}

// uses-cert: stamp GOLD F036-FFAE-1A17-F86D
std::expected<void, api::PortFailure> LongWorkerTask::submitJob(
    IBackgroundJob& job)
{
    return fill(Pending{&job});
}

// uses-cert: stamp GOLD AA55-51D7-4145-076E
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

// uses-cert: stamp GOLD 1FC1-1561-0713-C93E
void LongWorkerTask::run()
{
    while (run_.keepRunning()) {
        signal_.wait();
        completePending();
    }
}

// uses-cert: stamp GOLD 96CB-0644-EC00-1B5B
void LongWorkerTask::entry(void* context)
{
    auto* worker = static_cast<LongWorkerTask*>(context);
    worker->run();
    worker->tasks_.suspendCurrent();
}

// uses-cert: stamp GOLD B956-7576-55B7-1A8D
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
// uses-cert: stamp GOLD AB7D-3E7F-029C-83A9
void LongWorkerTask::perform(const LongWork& work)
{
    const boot::HttpResponse answer = work.endpoint.complete(work.request);
    busy_.store(false, std::memory_order_release);
    boot_shell::replyAndRelease(work.exchange, answer);
}

// uses-cert: stamp GOLD 8E02-A555-38AD-814E
void LongWorkerTask::perform(IBackgroundJob* job)
{
    job->run();
    busy_.store(false, std::memory_order_release);
}

}  // namespace net_shell
