// uses-cert: stamp-file GOLD 47C4-E578-AD74-4D3A
/// @file
/// The loop of the radio task.

#include "radio_shell/radio_task.hpp"

#include <algorithm>

#include "radio_shell/task_period_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD EAD2-ED47-3676-AE7E
RadioTask::RadioTask(const RadioTaskParts& parts) noexcept : parts_(parts)
{
}

// uses-cert: stamp GOLD F90F-0372-1D31-8BCA
void RadioTask::step()
{
    core::Delay<core::ms> wait = dueIn();
    if (wait <= core::Delay<core::ms>{0}) {
        runPeriodic();
        wait = core::Delay<core::ms>{0};
    }
    serve(wait);
}

// uses-cert: stamp GOLD 05D6-EE7C-46FD-CD2E
core::Delay<core::ms> RadioTask::dueIn() const
{
    return std::min(nextRefresh_, parts_.activities.nextDue()) -
           parts_.clock.now();
}

// uses-cert: stamp GOLD BD60-EECA-CF6B-721C
void RadioTask::runPeriodic()
{
    if (parts_.clock.now() >= nextRefresh_) {
        refresh();
        return;
    }
    parts_.activities.runDue(parts_.service);
}

// uses-cert: stamp GOLD 6202-5199-6651-88D6
void RadioTask::serve(core::Delay<core::ms> most)
{
    if (const auto taken = parts_.mailbox.take(most)) {
        parts_.mailbox.complete(taken->ticket, execute(taken->command));
    }
}

// uses-cert: stamp GOLD BCC3-BAC9-D395-E83B
void RadioTask::run(const boot::IRunCondition& condition)
{
    while (condition.keepRunning()) {
        step();
    }
}

// uses-cert: stamp GOLD E11B-C8CF-7CBB-8319
void RadioTask::refresh()
{
    // The health carries the outcome: there is no caller to answer.
    static_cast<void>(execute(radio::command::Refresh{}));
    // Keeps the pace, but never owes the periods a long command took.
    nextRefresh_ = std::max(nextRefresh_ + kRefreshPeriod,
                            parts_.clock.now() +
                                core::Delay<core::ms>{1});
}

// uses-cert: stamp GOLD 7CE1-342D-707A-CC07
radio::CommandStatus RadioTask::execute(const radio::RadioCommand& command)
{
    const radio::CommandStatus status = parts_.service.handle(command);
    const radio::RadioPublications read = parts_.service.publications();
    parts_.lists.publish(read.services);
    parts_.programmes.publish(read.programme, read.reception);
    parts_.activities.afterCommand(parts_.service);
    return status;
}

}  // namespace radio_shell
