// uses-cert: stamp-file GOLD 37B0-7AEF-B0CF-8D81
/// @file
/// What the radio task does besides the commands.
#pragma once

#include "core/monotonic_clock.hpp"
#include "radio/following_work.hpp"
#include "radio/radio_service.hpp"

namespace radio {

/// What the radio task does besides the commands. Only for that task.
// uses-cert: stamp GOLD FFCE-DB74-DE4D-BC88
class IRadioActivities {
public:
    virtual ~IRadioActivities() = default;

    /// After a command, before its caller has the reply.
    virtual void afterCommand(RadioService& service) = 0;

    /// Runs the job that is due, at most one.
    virtual void runDue(RadioService& service) = 0;

    /// When the next job is due.
    [[nodiscard]] virtual core::Instant<core::ms> nextDue() const = 0;
};

/// The periodic jobs. All must outlive the activities.
// uses-cert: stamp GOLD 8B48-6BB5-4503-7D6C
struct ActivityJobs {
    /// Reads the data of the programme on air.
    IFollowingWork& data;
};

/// When each job runs again.
// uses-cert: stamp GOLD 29BC-2A20-618F-F870
struct ActivitySchedule {
    core::Instant<core::ms> nextData{core::Delay<core::ms>{0}};
};

/// Decides which periodic job runs. The data job runs every
/// kDataPollPeriod and after each command.
// uses-cert: stamp GOLD 4753-549E-0FD2-E8D9
class RadioActivities final : public IRadioActivities {
public:
    /// The jobs and the clock must outlive the activities.
    RadioActivities(const ActivityJobs& jobs,
                    const core::IMonotonicClock& clock) noexcept;

    void afterCommand(RadioService& service) override;
    void runDue(RadioService& service) override;
    [[nodiscard]] core::Instant<core::ms> nextDue() const override;

private:
    /// Reads the data; with the analog side off, nothing plays.
    void readData(RadioService& service);

    ActivityJobs jobs_;
    const core::IMonotonicClock& clock_;
    ActivitySchedule schedule_{};
};

}  // namespace radio
