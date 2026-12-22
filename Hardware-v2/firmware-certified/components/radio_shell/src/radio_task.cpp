// uses-cert: stamp-file GOLD 55DA-7C68-18AB-5E43
/// @file
/// The loop of the radio task.

#include "radio_shell/radio_task.hpp"

#include <algorithm>

#include "radio_shell/task_period_constants.hpp"

namespace radio_shell {

// uses-cert: stamp GOLD 53DD-E05A-D17F-90F2
RadioTask::RadioTask(const RadioTaskParts& parts) noexcept : parts_(parts)
{
}

// uses-cert: stamp GOLD 2A33-9516-4723-DF89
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

// uses-cert: stamp GOLD C3D9-D0E7-4E70-ED09
void RadioTask::run(const boot::IRunCondition& condition)
{
    while (condition.keepRunning()) {
        step();
    }
}

// uses-cert: stamp GOLD AB7F-1687-8AF3-303D
void RadioTask::refresh()
{
    // The health carries the outcome: there is no caller to answer.
    static_cast<void>(execute(radio::command::Refresh{}));
    // Keeps the pace, but never owes the periods a long command took.
    nextRefresh_ = std::max(nextRefresh_ + kRefreshPeriod,
                            parts_.clock.now() +
                                core::Delay<core::ms>{1});
}

// uses-cert: stamp GOLD 324E-BA44-63E0-0B8B
radio::CommandStatus RadioTask::execute(const radio::RadioCommand& command)
{
    const radio::CommandStatus status = parts_.service.handle(command);
    const radio::RadioPublications read = parts_.service.publications();
    parts_.lists.publish(read.services);
    parts_.programmes.publish(read.programme, read.reception);
    return status;
}

}  // namespace radio_shell
