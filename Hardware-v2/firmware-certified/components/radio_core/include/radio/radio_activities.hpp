// uses-cert: stamp-file GOLD 0FA7-D3DA-FDA6-C1AA
/// @file
/// What the radio task does besides the commands.
#pragma once

#include <array>
#include <cstddef>

#include "core/monotonic_clock.hpp"
#include "radio/activity_constants.hpp"
#include "radio/following_work.hpp"
#include "radio/radio_service.hpp"

namespace radio {

/// What the radio task does besides the commands. Only for that task.
// uses-cert: stamp GOLD D102-E6FC-87AB-50F0
class IRadioActivities {
public:
    virtual ~IRadioActivities() = default;

    /// After a command, before its caller has the reply.
    virtual void afterCommand(RadioService& service) = 0;

    /// Before a command of a user reaches the radio.
    // uses-cert: stamp GOLD 1B69-78DA-F175-88E7
    virtual void beforeCommand(RadioService&, const RadioCommand&) {}

    /// Runs the job that is due, at most one.
    virtual void runDue(RadioService& service) = 0;

    /// When the next job is due.
    [[nodiscard]] virtual core::Instant<core::ms> nextDue() const = 0;
};

/// The periodic jobs. All must outlive the activities.
// uses-cert: stamp GOLD 0921-F595-931B-3B47
struct ActivityJobs {
    /// Reads the data of the programme on air.
    IFollowingWork& data;
    /// Reads the RDS of the FM station.
    IFollowingWork& rds;
    /// Follows the programme to a better source.
    IFollowingWork& follow;
};

/// One periodic job and when it runs again.
// uses-cert: stamp GOLD 7432-27A7-4C10-1EED
struct PeriodicJob {
    IFollowingWork& work;
    core::Delay<core::ms> period;
    core::Instant<core::ms> next{core::Delay<core::ms>{0}};
};

/// Decides which periodic job runs: the one that has waited the longest.
/// The data job runs every kDataPollPeriod and after each command, the RDS
/// job every kRdsPollPeriod, following as often as it asks.
// uses-cert: stamp GOLD E731-CC29-C457-F7D0
class RadioActivities final : public IRadioActivities {
public:
    /// The jobs and the clock must outlive the activities.
    RadioActivities(const ActivityJobs& jobs,
                    const core::IMonotonicClock& clock) noexcept;

    void afterCommand(RadioService& service) override;
    void beforeCommand(RadioService& service,
                       const RadioCommand& command) override;
    void runDue(RadioService& service) override;
    [[nodiscard]] core::Instant<core::ms> nextDue() const override;

private:
    /// Runs one job; with the analog side off, nothing plays.
    static void run(RadioService& service, IFollowingWork& work);

    std::array<PeriodicJob, kPeriodicJobs> periodic_;
    const core::IMonotonicClock& clock_;
};

}  // namespace radio
