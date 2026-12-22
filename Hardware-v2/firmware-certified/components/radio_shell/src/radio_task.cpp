// uses-cert: stamp-file GOLD 8587-8E50-A62D-7C8C
/// @file
/// The loop of the radio task.

#include "radio_shell/radio_task.hpp"

#include <algorithm>

#include "radio_shell/task_period_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD F289-A03F-F586-0890
RadioTask::RadioTask(const RadioTaskParts& parts) noexcept : parts_(parts)
{
}

// uses-cert: stamp GOLD 0081-B050-7B2D-9234
void RadioTask::step()
{
    if (parts_.service.scanActivity() == radio::ScanActivity::Running) {
        scanTurn();
        return;
    }
    core::Delay<core::ms> wait = dueIn();
    if (wait <= core::Delay<core::ms>{0}) {
        runPeriodic();
        wait = core::Delay<core::ms>{0};
    }
    serve(wait);
}

// uses-cert: stamp GOLD 3B38-B270-872B-28DB
core::Delay<core::ms> RadioTask::dueIn() const
{
    return std::min(nextRefresh_, parts_.activities.nextDue()) -
           parts_.clock.now();
}

// uses-cert: stamp GOLD B8B0-6F57-E730-F5B4
void RadioTask::runPeriodic()
{
    if (parts_.clock.now() >= nextRefresh_) {
        refresh();
        return;
    }
    parts_.activities.runDue(parts_.service);
}

// uses-cert: stamp GOLD A96F-0687-0AA3-0FBA
void RadioTask::serve(core::Delay<core::ms> most)
{
    if (const auto taken = parts_.mailbox.take(most)) {
        parts_.mailbox.complete(taken->ticket, execute(taken->command));
    }
}

// uses-cert: stamp GOLD 683E-B11B-48D3-8A2F
void RadioTask::run(const boot::IRunCondition& condition)
{
    while (condition.keepRunning()) {
        step();
    }
}

// uses-cert: stamp GOLD 0379-E588-D2BA-63C2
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

// uses-cert: stamp GOLD 8E71-5884-7903-9CE3
void RadioTask::refresh()
{
    // The health carries the outcome: there is no caller to answer.
    static_cast<void>(execute(radio::command::Refresh{}));
    // Keeps the pace, but never owes the periods a long command took.
    nextRefresh_ = std::max(nextRefresh_ + kRefreshPeriod,
                            parts_.clock.now() +
                                core::Delay<core::ms>{1});
}

// uses-cert: stamp GOLD FFB3-864E-4F9A-2D6B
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
