// uses-cert: stamp-file GOLD 3324-099F-214C-EDC9
/// @file
/// What the radio task does besides the commands.
#pragma once

#include <array>
#include <cstddef>

#include "core/monotonic_clock.hpp"
#include "radio/activity_constants.hpp"
#include "radio/following_work.hpp"
#include "radio/radio_service.hpp"
#include "radio/ticker.hpp"

namespace radio {

/// What the radio task does besides the commands. Only for that task.
// uses-cert: stamp GOLD 3E1E-BF2B-FA6B-6E8E
class IRadioActivities {
public:
    /// Lets the concrete activities release their resources.
    virtual ~IRadioActivities() = default;

    /// After a command, before its caller has the reply.
    virtual void afterCommand(RadioService& service) = 0;

    /// Before a command of a user reaches the radio.
    // uses-cert: stamp GOLD 7B68-5DEF-FE41-2A45
    virtual void beforeCommand(RadioService&, const RadioCommand&) {}

    /// Runs the job that is due, at most one.
    virtual void runDue(RadioService& service) = 0;

    /// When the next job is due.
    [[nodiscard]] virtual core::Instant<core::ms> nextDue() const = 0;
};

/// The periodic jobs. All must outlive the activities.
// uses-cert: stamp GOLD 0B1B-E3CA-BA45-CFED
struct ActivityJobs {
    /// Reads the data of the programme on air.
    IFollowingWork& data;
    /// Reads the RDS of the FM station.
    IFollowingWork& rds;
    /// Follows the programme to a better source.
    IFollowingWork& follow;
    /// Shows the held picture of the slideshow; needs no chip.
    ITicker& slides;
};

/// One periodic job and when it runs again.
// uses-cert: stamp GOLD 650D-2B92-6109-A4C4
struct PeriodicJob {
    /// The job.
    IFollowingWork& work;
    /// How often it runs.
    core::Delay<core::ms> period;
    /// When it runs next.
    core::Instant<core::ms> next{core::Delay<core::ms>{0}};
};

/// Decides which periodic job runs: the one that has waited the longest.
/// The data job runs every kDataPollPeriod and after each command, the RDS
/// job every kRdsPollPeriod, following as often as it asks; the ticker
/// looks at the time at each runDue.
// uses-cert: stamp GOLD 3D7D-140C-7A18-FE3C
class RadioActivities final : public IRadioActivities {
public:
    /// The jobs and the clock must outlive the activities.
    RadioActivities(const ActivityJobs& jobs,
                    const core::IMonotonicClock& clock) noexcept;

    /// Reads the data of the programme at once.
    void afterCommand(RadioService& service) override;
    void beforeCommand(RadioService& service,
                       const RadioCommand& command) override;
    /// Ticks, then runs the job that has waited the longest, if due.
    void runDue(RadioService& service) override;
    /// When the next job is due.
    [[nodiscard]] core::Instant<core::ms> nextDue() const override;

private:
    /// Runs one job; with the analog side off, nothing plays.
    static void run(RadioService& service, IFollowingWork& work);

    std::array<PeriodicJob, kPeriodicJobs> periodic_;
    const core::IMonotonicClock& clock_;
    ITicker& ticker_;
};

}  // namespace radio
