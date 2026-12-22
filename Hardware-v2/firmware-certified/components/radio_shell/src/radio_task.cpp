// uses-cert: stamp-file GOLD FEA8-57F1-A216-D3B7
/// @file
/// The loop of the radio task.

#include "radio_shell/radio_task.hpp"

#include <algorithm>

#include "radio_shell/task_period_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD F08B-1935-3DB8-1EF4
RadioTask::RadioTask(const RadioTaskParts& parts) noexcept : parts_(parts)
{
}

// uses-cert: stamp GOLD AD6E-FF40-BC1F-7096
void RadioTask::step()
{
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

// uses-cert: stamp GOLD AC13-6341-0AB3-23EA
void RadioTask::run(const boot::IRunCondition& condition)
{
    while (condition.keepRunning()) {
        step();
    }
}

// uses-cert: stamp GOLD EBF3-CBB6-541F-6C3F
void RadioTask::refresh()
{
    // The health carries the outcome: there is no caller to answer.
    static_cast<void>(execute(radio::command::Refresh{}));
    // Keeps the pace, but never owes the periods a long command took.
    nextRefresh_ = std::max(nextRefresh_ + kRefreshPeriod,
                            parts_.clock.now() +
                                core::Delay<core::ms>{1});
}

// uses-cert: stamp GOLD B16B-2133-2411-E25B
radio::CommandStatus RadioTask::execute(const radio::RadioCommand& command)
{
    const radio::CommandStatus status = parts_.service.handle(command);
    parts_.lists.publish(parts_.service.services());
    return status;
}

}  // namespace radio_shell
