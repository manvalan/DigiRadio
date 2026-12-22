// uses-cert: stamp-file GOLD 1A93-870F-6FF9-5A80
/// @file
/// The loop of the radio task.
#pragma once

#include <cstdint>

#include "boot/run_condition.hpp"
#include "radio/radio_command.hpp"
#include "radio/radio_service.hpp"
#include "radio/service_list_box.hpp"
#include "core/monotonic_clock.hpp"
#include "radio_shell/radio_mailbox.hpp"

namespace radio_shell {

/// What the task works with. All must outlive it.
// uses-cert: stamp GOLD E0F0-704E-83E5-7FD9
struct RadioTaskParts {
    /// The radio; only this task calls it after this.
    radio::RadioService& service;
    /// Where the commands come from.
    RadioMailbox& mailbox;
    /// Where the DAB services are published.
    radio::ServiceListBox& lists;
    /// The clock of the refresh.
    const core::IMonotonicClock& clock;
};

/// Carries out one command at a time and a Refresh every kRefreshPeriod,
/// also under a stream of commands. While a scan runs, a waiting command
/// goes first, otherwise the scan has its turn, and no Refresh is made.
/// After each it publishes the DAB services, before the caller of a command
/// has its reply. The composition registers the heartbeat and starts run()
/// on a task of its own, with at least 8 KB of stack.
// uses-cert: stamp GOLD 48E7-7F4C-D9D5-9477
class RadioTask {
public:
    /// The first step refreshes.
    explicit RadioTask(const RadioTaskParts& parts) noexcept;

    /// One turn of the loop: a turn of the scan, or the refresh when it is
    /// due, otherwise the next command, waited for until then.
    void step();

    /// Steps while the condition holds.
    void run(const boot::IRunCondition& condition);

private:
    /// Takes a waiting command, or else gives the scan its turn.
    void scanTurn();

    /// Refreshes and plans the next refresh.
    void refresh();

    /// Hands the command to the radio, then publishes the services.
    [[nodiscard]] radio::CommandStatus execute(
        const radio::RadioCommand& command);

    RadioTaskParts parts_;
    core::Instant<core::ms> nextRefresh_{
        core::Delay<core::ms>{0}};
};

}  // namespace radio_shell
