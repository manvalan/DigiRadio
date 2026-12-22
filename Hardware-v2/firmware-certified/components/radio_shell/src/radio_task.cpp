// uses-cert: stamp-file GOLD 277C-83BA-0F2F-A5A5
/// @file
/// The loop of the radio task.

#include "radio_shell/radio_task.hpp"

#include <algorithm>

#include "radio_shell/task_period_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 1D90-4E93-B941-F315
RadioTask::RadioTask(const RadioTaskParts& parts) noexcept : parts_(parts)
{
}

// uses-cert: stamp GOLD C063-A654-DF06-CF7B
void RadioTask::step()
{
    if (parts_.service.scanActivity() == radio::ScanActivity::Running) {
        scanTurn();
        return;
    }
    const core::Instant<core::ms> now = parts_.clock.now();
    if (now >= nextRefresh_) {
        refresh();
        return;
    }
    const core::Delay<core::ms> left = nextRefresh_ - now;
    if (const auto taken = parts_.mailbox.take(left)) {
        parts_.mailbox.complete(taken->ticket, execute(taken->command));
    }
}

// uses-cert: stamp GOLD 2C61-7A98-7C5C-D93B
void RadioTask::run(const boot::IRunCondition& condition)
{
    while (condition.keepRunning()) {
        step();
    }
}

// uses-cert: stamp GOLD 8157-BB09-4DBD-7C77
void RadioTask::scanTurn()
{
    const core::Delay<core::ms> noWait{0};
    if (const auto taken = parts_.mailbox.take(noWait)) {
        parts_.mailbox.complete(taken->ticket, execute(taken->command));
        return;
    }
    // The published scan data carries the outcome.
    static_cast<void>(execute(radio::command::AdvanceScan{}));
}

// uses-cert: stamp GOLD 60B0-7408-37CF-2324
void RadioTask::refresh()
{
    // The health carries the outcome: there is no caller to answer.
    static_cast<void>(execute(radio::command::Refresh{}));
    // Keeps the pace, but never owes the periods a long command took.
    nextRefresh_ = std::max(nextRefresh_ + kRefreshPeriod,
                            parts_.clock.now() +
                                core::Delay<core::ms>{1});
}

// uses-cert: stamp GOLD 0C0C-E7B4-5FF2-06FF
radio::CommandStatus RadioTask::execute(const radio::RadioCommand& command)
{
    const radio::CommandStatus status = parts_.service.handle(command);
    parts_.lists.publish(parts_.service.services());
    return status;
}

}  // namespace radio_shell
