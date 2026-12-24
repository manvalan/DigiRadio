// uses-cert: stamp-file GOLD 1606-26E0-5F4C-DE05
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
// uses-cert: stamp GOLD D374-BD47-F3DA-0C6A
class ScanRunner {
public:
    /// Both must outlive the runner.
    ScanRunner(const ScanContext& context, IScanJobFactory& jobs) noexcept;

    /// Boots the band and starts the job. Busy while one runs;
    /// BadArgument when there is no job for the request.
    [[nodiscard]] RadioStatus start(const ScanRequest& request);

    /// Gives the job its next turn and ends it when it is over. Ok, with
    /// nothing done, when none runs.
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
    /// Boots the band of the request.
    [[nodiscard]] RadioStatus prepare(const ScanRequest& request);

    /// Publishes how the job ended and forgets it.
    void conclude(ScanStep step);

    /// Gives back what played, unless the job ended on its station.
    void giveBack(const ScanOutcome& outcome);

    /// Mutes or unmutes the application that runs.
    void setMute(AudioMute mute);

    ScanContext context_;
    IScanJobFactory& jobs_;
    IScanJob* job_ = nullptr;
    RadioDesk desk_;
    std::optional<Listening> before_{};
    ScanKind kind_{ScanKind::Full};
};

}  // namespace radio
