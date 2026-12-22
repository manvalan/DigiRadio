// uses-cert: stamp-file GOLD 7F0E-5769-B3F6-00F6
/// @file
/// The loop of the radio task.
#pragma once

#include <cstdint>

#include "boot/run_condition.hpp"
#include "radio/radio_command.hpp"
#include "radio/radio_service.hpp"
#include "radio/rds_box.hpp"
#include "radio/service_list_box.hpp"
#include "core/monotonic_clock.hpp"
#include "radio_shell/radio_mailbox.hpp"

namespace radio_shell {

/// What the task works with. All must outlive it.
// uses-cert: stamp GOLD 0F2F-E150-E153-66FE
struct RadioTaskParts {
    /// The radio; only this task calls it after this.
    radio::RadioService& service;
    /// Where the commands come from.
    RadioMailbox& mailbox;
    /// Where the DAB services are published.
    radio::ServiceListBox& lists;
    /// The clock of the refresh.
    const core::IMonotonicClock& clock;
    /// Where the RDS is published.
    radio::RdsBox& programmes;
};

/// Carries out one command at a time and a Refresh every kRefreshPeriod,
/// also under a stream of commands. After each it publishes the DAB
/// services and the RDS, before the caller of a command has its reply. The
/// composition registers the heartbeat and starts run() on a task of its
/// own, with at least 8 KB of stack.
// uses-cert: stamp GOLD 411F-FA2C-3C03-4E28
class RadioTask {
public:
    /// The first step refreshes.
    explicit RadioTask(const RadioTaskParts& parts) noexcept;

    /// One turn of the loop: the refresh when it is due, otherwise the next
    /// command, waiting for it at most until the refresh is due.
    void step();

    /// Steps while the condition holds.
    void run(const boot::IRunCondition& condition);

private:
    /// Refreshes and plans the next refresh.
    void refresh();

    /// Hands the command to the radio, then publishes what it read.
    [[nodiscard]] radio::CommandStatus execute(
        const radio::RadioCommand& command);

    RadioTaskParts parts_;
    core::Instant<core::ms> nextRefresh_{
        core::Delay<core::ms>{0}};
};

}  // namespace radio_shell
