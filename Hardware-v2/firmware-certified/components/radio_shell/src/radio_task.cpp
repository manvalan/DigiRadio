// uses-cert: stamp-file GOLD D532-E729-C39F-F196
/// @file
/// The loop of the radio task.

#include "radio_shell/radio_task.hpp"

#include <algorithm>

#include "radio_shell/task_period_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD D5C0-F9C7-1707-3B32
RadioTask::RadioTask(const RadioTaskParts& parts) noexcept : parts_(parts)
{
}

// uses-cert: stamp GOLD 9421-89CD-D0A0-344E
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

// uses-cert: stamp GOLD FF62-B058-BD78-A8B8
core::Delay<core::ms> RadioTask::dueIn() const
{
    return std::min(nextRefresh_, parts_.activities.nextDue()) -
           parts_.clock.now();
}

// uses-cert: stamp GOLD 9192-BD52-C4B9-A00B
void RadioTask::runPeriodic()
{
    if (parts_.clock.now() >= nextRefresh_) {
        refresh();
        return;
    }
    parts_.activities.runDue(parts_.service);
}

// uses-cert: stamp GOLD AB7F-1537-E390-FBC1
void RadioTask::serve(core::Delay<core::ms> most)
{
    if (const auto taken = parts_.mailbox.take(most)) {
        answer(*taken);
    }
}

// uses-cert: stamp GOLD 543B-F00A-D01F-96D1
void RadioTask::run(const boot::IRunCondition& condition)
{
    while (condition.keepRunning()) {
        step();
    }
}

// uses-cert: stamp GOLD DEFF-55BB-7BD3-6E4E
void RadioTask::scanTurn()
{
    const core::Delay<core::ms> noWait{0};
    if (const auto taken = parts_.mailbox.take(noWait)) {
        answer(*taken);
        return;
    }
    // The published scan data carries the outcome.
    static_cast<void>(execute(radio::command::AdvanceScan{}));
}

// uses-cert: stamp GOLD ADF1-660A-2E35-5333
void RadioTask::answer(const TakenCommand& taken)
{
    parts_.activities.beforeCommand(parts_.service, taken.command);
    parts_.mailbox.complete(taken.ticket, execute(taken.command));
}

// uses-cert: stamp GOLD 57FB-2D38-07F2-A4EF
void RadioTask::refresh()
{
    // The health carries the outcome: there is no caller to answer.
    static_cast<void>(execute(radio::command::Refresh{}));
    // Keeps the pace, but never owes the periods a long command took.
    nextRefresh_ = std::max(nextRefresh_ + kRefreshPeriod,
                            parts_.clock.now() +
                                core::Delay<core::ms>{1});
}

// uses-cert: stamp GOLD 45D5-7DD0-B45C-FC2D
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
