// uses-cert: stamp-file GOLD A3C6-DE99-EE7E-E04D
/// @file
/// The loop of the radio task.

#include "radio_shell/radio_task.hpp"

#include <algorithm>

#include "radio_shell/task_period_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 6468-B5B5-3448-81E2
RadioTask::RadioTask(const RadioTaskParts& parts) noexcept : parts_(parts)
{
}

// uses-cert: stamp GOLD C53E-9AEE-48E1-F77D
void RadioTask::step()
{
    const std::uint64_t now = parts_.clock.nowMs();
    if (now >= nextRefreshMs_) {
        refresh();
        return;
    }
    const radio::WaitMs left{
        static_cast<std::uint32_t>(nextRefreshMs_ - now)};
    if (const auto taken = parts_.mailbox.take(left)) {
        parts_.mailbox.complete(taken->ticket, execute(taken->command));
    }
}

// uses-cert: stamp GOLD 9D39-70AF-B006-FF83
void RadioTask::run(const boot::IRunCondition& condition)
{
    while (condition.keepRunning()) {
        step();
    }
}

// uses-cert: stamp GOLD 6580-77E3-13EC-4C78
void RadioTask::refresh()
{
    // The health carries the outcome: there is no caller to answer.
    static_cast<void>(execute(radio::command::Refresh{}));
    // Keeps the pace, but never owes the periods a long command took.
    nextRefreshMs_ = std::max(nextRefreshMs_ + kRefreshPeriod.count,
                              parts_.clock.nowMs() + 1);
}

// uses-cert: stamp GOLD 877F-48F8-8A13-9093
radio::CommandStatus RadioTask::execute(const radio::RadioCommand& command)
{
    const radio::CommandStatus status = parts_.service.handle(command);
    parts_.lists.publish(parts_.service.services());
    return status;
}

}  // namespace radio_shell
