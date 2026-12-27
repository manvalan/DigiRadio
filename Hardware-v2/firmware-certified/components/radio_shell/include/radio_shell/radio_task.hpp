// uses-cert: stamp-file GOLD 1F4D-EA2C-6E2C-8E4C
/// @file
/// The loop of the radio task.
#pragma once

#include <cstdint>

#include "boot/run_condition.hpp"
#include "radio/radio_activities.hpp"
#include "radio/radio_command.hpp"
#include "radio/radio_service.hpp"
#include "radio/rds_box.hpp"
#include "radio/service_list_box.hpp"
#include "radio/slide_health_feed.hpp"
#include "core/monotonic_clock.hpp"
#include "radio_shell/radio_mailbox.hpp"

namespace radio_shell {

/// What the task works with. All must outlive it.
// uses-cert: stamp GOLD 73CF-316E-3319-69DF
struct RadioTaskParts {
    /// The radio; only this task calls it after this.
    radio::RadioService& service;
    /// Where the commands come from.
    RadioMailbox& mailbox;
    /// Where the DAB services are published.
    radio::ServiceListBox& lists;
    /// The clock of the refresh.
    const core::IMonotonicClock& clock;
    /// The periodic jobs besides the refresh.
    radio::IRadioActivities& activities;
    /// Where the RDS is published after a command.
    radio::RdsBox& programmes;
    /// Publishes the health of the slideshow after a command or a job.
    radio::SlideHealthFeed& slides;
};

/// Carries out one command at a time, a Refresh every kRefreshPeriod and
/// the jobs of the activities, also under a stream of commands. While a
/// scan runs, a waiting command goes first, otherwise the scan has its
/// turn, and neither a Refresh nor a periodic job is started. After each
/// command it publishes the DAB services, the RDS and the health of the
/// slideshow and lets the activities follow, before the caller of a command
/// has its reply; after each periodic job it publishes the health of the
/// slideshow, which the jobs fill. The
/// composition registers the heartbeat and starts run() on a task of its
/// own, with at least 8 KB of stack.
// uses-cert: stamp GOLD 1283-F79C-BDCD-D1DE
class RadioTask {
public:
    /// The first step refreshes.
    explicit RadioTask(const RadioTaskParts& parts) noexcept;

    /// One turn of the loop: a turn of the scan; otherwise at most one
    /// periodic job, then at most one command, waited for at most until the
    /// next job is due.
    void step();

    /// Steps while the condition holds.
    void run(const boot::IRunCondition& condition);

private:
    /// How long until the next job is due; not positive when one is.
    [[nodiscard]] core::Delay<core::ms> dueIn() const;

    /// Runs the refresh when it is due, otherwise the job that is.
    void runPeriodic();

    /// Carries out the next command, waiting for it at most that long.
    void serve(core::Delay<core::ms> most);

    /// Takes a waiting command, or else gives the scan its turn.
    void scanTurn();

    /// Refreshes and plans the next refresh.
    void refresh();

    /// Carries out a command that a caller waits for, after following has
    /// let go of the chip.
    void answer(const TakenCommand& taken);

    /// Hands the command to the radio, then publishes what it read.
    [[nodiscard]] radio::CommandStatus execute(
        const radio::RadioCommand& command);

    RadioTaskParts parts_;
    core::Instant<core::ms> nextRefresh_{
        core::Delay<core::ms>{0}};
};

}  // namespace radio_shell
