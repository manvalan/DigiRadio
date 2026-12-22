// uses-cert: stamp-file GOLD AFF4-E313-9887-2F49
/// @file
/// What the radio task does besides the commands.
#pragma once

#include <array>
#include <cstddef>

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
// uses-cert: stamp GOLD C108-A062-885D-C208
struct ActivityJobs {
    /// Reads the data of the programme on air.
    IFollowingWork& data;
    /// Reads the RDS of the FM station.
    IFollowingWork& rds;
};

/// One periodic job and when it runs again.
// uses-cert: stamp GOLD 7432-27A7-4C10-1EED
struct PeriodicJob {
    IFollowingWork& work;
    core::Delay<core::ms> period;
    core::Instant<core::ms> next{core::Delay<core::ms>{0}};
};

/// How many periodic jobs there are.
constexpr std::size_t kPeriodicJobs = 2;

/// Decides which periodic job runs: the one that has waited the longest.
/// The data job runs every kDataPollPeriod and after each command, the RDS
/// job every kRdsPollPeriod.
// uses-cert: stamp GOLD 2A5A-14A2-F612-83A6
class RadioActivities final : public IRadioActivities {
public:
    /// The jobs and the clock must outlive the activities.
    RadioActivities(const ActivityJobs& jobs,
                    const core::IMonotonicClock& clock) noexcept;

    void afterCommand(RadioService& service) override;
    void runDue(RadioService& service) override;
    [[nodiscard]] core::Instant<core::ms> nextDue() const override;

private:
    /// Runs one job; with the analog side off, nothing plays.
    static void run(RadioService& service, IFollowingWork& work);

    std::array<PeriodicJob, kPeriodicJobs> periodic_;
    const core::IMonotonicClock& clock_;
};

}  // namespace radio
