// uses-cert: stamp-file GOLD 96F3-E88B-0902-696D
/// @file
/// Runs one long operation at a time.
#pragma once

#include <optional>

#include "radio/property_constants.hpp"
#include "radio/radio_desk.hpp"
#include "radio/radio_error.hpp"
#include "radio/scan_job.hpp"
#include "radio/scan_types.hpp"

namespace radio {

/// Starts a job, gives it turns and ends it. Only for the radio task. A
/// scan is silent; at its end what played comes back, unless a seek or a
/// Find stopped on what it looked for.
// uses-cert: stamp GOLD 78A6-B0B4-551E-B5C5
class ScanRunner {
public:
    /// Both must outlive the runner.
    ScanRunner(const ScanContext& context, IScanJobFactory& jobs) noexcept;

    /// Starts the job, Preparing: its band boots in the first turn. Busy
    /// while one runs; BadArgument when there is no job for the request.
    [[nodiscard]] RadioStatus start(const ScanRequest& request);

    /// Gives the job its next turn and ends it when it is over; the first
    /// turn boots the band and mutes the chip first. A band that does not
    /// boot fails the job, gives back what played and answers the error.
    /// Ok, with nothing done, when none runs.
    [[nodiscard]] RadioStatus advance();

    /// Stops the job: the operation failed.
    void cancel();

    /// Like cancel, for a command of the user that takes over.
    void discard();

    /// Forgets the job without using the bus: the chip is gone.
    void drop();

    /// Whether a job runs.
    [[nodiscard]] ScanActivity activity() const noexcept;

private:
    /// Notes what plays and the request, and publishes the job as
    /// running: Preparing.
    void beginPreparing(const ScanRequest& request);

    /// Boots the band the job is Preparing for, if any, mutes the chip
    /// unless the job is a seek, and leaves Preparing.
    [[nodiscard]] RadioStatus prepare();

    /// Publishes how the job ended, with the fault that ended it if
    /// given, and forgets it.
    void conclude(ScanStep step,
                  const std::optional<ScanFault>& fault = std::nullopt);

    /// Gives back what played, unless the job ended on its station; counts
    /// the station left tuned as a tune of the radio (SelfTunes).
    void giveBack(const ScanOutcome& outcome);

    ScanContext context_;
    IScanJobFactory& jobs_;
    IScanJob* job_ = nullptr;
    RadioDesk desk_;
    std::optional<Listening> before_{};
    ScanKind kind_{ScanKind::Full};
    /// The band still to boot: while it is set, the job is Preparing.
    std::optional<Band> preparing_{};
};

}  // namespace radio
