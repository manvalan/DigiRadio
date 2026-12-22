// uses-cert: stamp-file GOLD 5941-CB73-EEE4-D603
/// @file
/// The long worker: one slot, filled by submit and emptied by the task.

#include "net_shell/long_worker_task.hpp"

#include "boot_shell/deferred_exchange.hpp"
#include "net_shell/long_task_constants.hpp"

namespace net_shell {

// uses-cert: stamp GOLD C7DC-7FD3-9ED5-94CF
LongWorkerTask::LongWorkerTask(boot_shell::IEspTaskApi& tasks,
                               IWorkSignal& signal,
                               const boot::IRunCondition& run) noexcept
    : tasks_(tasks), signal_(signal), run_(run)
{
}

// uses-cert: stamp GOLD 9BC1-FA7D-BA59-0C6D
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

// uses-cert: stamp GOLD 3784-87E9-F4F5-E987
std::expected<void, api::PortFailure> LongWorkerTask::submit(
    const LongWork& work)
{
    if (busy_.exchange(true, std::memory_order_acq_rel)) {
        return std::unexpected(api::PortFailure::Busy);
    }
    pending_.emplace(work);
    signal_.raise();
    return {};
}

// uses-cert: stamp GOLD D43E-B04A-E67A-4E1A
void LongWorkerTask::run()
{
    while (run_.keepRunning()) {
        signal_.wait();
        completePending();
    }
}

// uses-cert: stamp GOLD 0D02-8DB2-C24C-E417
void LongWorkerTask::entry(void* context)
{
    auto* worker = static_cast<LongWorkerTask*>(context);
    worker->run();
    worker->tasks_.suspendCurrent();
}

/// The slot is freed before the answer is sent, so that a client that has
/// the answer can at once ask for the next operation.
// uses-cert: stamp GOLD 0098-D17D-3F01-CEDD
void LongWorkerTask::completePending()
{
    if (!pending_) {
        return;
    }
    const LongWork work = *pending_;
    pending_.reset();
    const boot::HttpResponse answer = work.endpoint.complete(work.request);
    busy_.store(false, std::memory_order_release);
    boot_shell::replyAndRelease(work.exchange, answer);
}

}  // namespace net_shell
