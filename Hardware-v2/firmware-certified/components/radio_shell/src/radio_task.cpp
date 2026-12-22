// uses-cert: stamp-file GOLD F124-7E2A-A5ED-077B
/// @file
/// The loop of the radio task.

#include "radio_shell/radio_task.hpp"

#include <algorithm>

#include "radio_shell/task_period_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 125D-A0D8-764C-6337
RadioTask::RadioTask(const RadioTaskParts& parts) noexcept : parts_(parts)
{
}

// uses-cert: stamp GOLD E0A9-F385-BD67-DD59
void RadioTask::step()
{
    core::Delay<core::ms> wait = dueIn();
    if (wait <= core::Delay<core::ms>{0}) {
        runPeriodic();
        wait = core::Delay<core::ms>{0};
    }
    serve(wait);
}

// uses-cert: stamp GOLD D528-A9EC-29C3-4284
core::Delay<core::ms> RadioTask::dueIn() const
{
    return std::min(nextRefresh_, parts_.activities.nextDue()) -
           parts_.clock.now();
}

// uses-cert: stamp GOLD 5D4E-11B8-E864-B75C
void RadioTask::runPeriodic()
{
    if (parts_.clock.now() >= nextRefresh_) {
        refresh();
        return;
    }
    parts_.activities.runDue(parts_.service);
}

// uses-cert: stamp GOLD 3846-3E00-A340-1911
void RadioTask::serve(core::Delay<core::ms> most)
{
    if (const auto taken = parts_.mailbox.take(most)) {
        parts_.mailbox.complete(taken->ticket, execute(taken->command));
    }
}

// uses-cert: stamp GOLD CFE8-F327-CBA4-D820
void RadioTask::run(const boot::IRunCondition& condition)
{
    while (condition.keepRunning()) {
        step();
    }
}

// uses-cert: stamp GOLD 4910-B1E7-19CD-60BC
void RadioTask::refresh()
{
    // The health carries the outcome: there is no caller to answer.
    static_cast<void>(execute(radio::command::Refresh{}));
    // Keeps the pace, but never owes the periods a long command took.
    nextRefresh_ = std::max(nextRefresh_ + kRefreshPeriod,
                            parts_.clock.now() +
                                core::Delay<core::ms>{1});
}

// uses-cert: stamp GOLD CE82-9BB9-01DE-E5BC
radio::CommandStatus RadioTask::execute(const radio::RadioCommand& command)
{
    const radio::CommandStatus status = parts_.service.handle(command);
    parts_.lists.publish(parts_.service.services());
    parts_.activities.afterCommand(parts_.service);
    return status;
}

}  // namespace radio_shell
