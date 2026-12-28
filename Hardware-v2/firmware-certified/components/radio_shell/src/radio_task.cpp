// uses-cert: stamp-file GOLD 4538-F787-6239-9263
/// @file
/// The loop of the radio task.

#include "radio_shell/radio_task.hpp"

#include <algorithm>

#include "radio_shell/task_period_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD ADCE-FCBE-5187-F0B3
RadioTask::RadioTask(const RadioTaskParts& parts) noexcept : parts_(parts)
{
}

// uses-cert: stamp GOLD 9D61-4442-B130-9DAF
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

// uses-cert: stamp GOLD F6DE-28AB-21FA-A4C3
core::Delay<core::ms> RadioTask::dueIn() const
{
    return std::min(nextRefresh_, parts_.activities.nextDue()) -
           parts_.clock.now();
}

// uses-cert: stamp GOLD 7874-E236-338E-BF13
void RadioTask::runPeriodic()
{
    if (parts_.clock.now() >= nextRefresh_) {
        refresh();
        return;
    }
    parts_.activities.runDue(parts_.service);
}

// uses-cert: stamp GOLD E74A-00BA-C234-AFD0
void RadioTask::serve(core::Delay<core::ms> most)
{
    if (const auto taken = parts_.mailbox.take(most)) {
        answer(*taken);
    }
}

// uses-cert: stamp GOLD AFE6-2209-1F04-0C06
void RadioTask::run(const boot::IRunCondition& condition)
{
    while (condition.keepRunning()) {
        step();
    }
}

// uses-cert: stamp GOLD 8FDA-FDEB-2D72-551C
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

// uses-cert: stamp GOLD 6503-C7BA-F052-466C
void RadioTask::answer(const TakenCommand& taken)
{
    parts_.activities.beforeCommand(parts_.service, taken.command);
    parts_.mailbox.complete(taken.ticket, execute(taken.command));
}

// uses-cert: stamp GOLD 5FF8-80B0-0276-1741
void RadioTask::refresh()
{
    // The health carries the outcome: there is no caller to answer.
    static_cast<void>(execute(radio::command::Refresh{}));
    // Keeps the pace, but never owes the periods a long command took.
    nextRefresh_ = std::max(nextRefresh_ + kRefreshPeriod,
                            parts_.clock.now() +
                                core::Delay<core::ms>{1});
}

// uses-cert: stamp GOLD 26C4-775F-79D0-AA59
radio::CommandStatus RadioTask::execute(const radio::RadioCommand& command)
{
    const radio::CommandStatus status = parts_.service.handle(command);
    const radio::RadioPublications read = parts_.service.publications();
    // A tune command, if any, is the later tune: it is stamped last.
    parts_.tunes.noteSelfTunes(read.selfTunes);
    parts_.tunes.note(command, status.outcome);
    parts_.lists.publish(read.services);
    parts_.programmes.publish(read.programme, read.reception);
    parts_.activities.afterCommand(parts_.service);
    return status;
}

}  // namespace radio_shell
