// uses-cert: stamp-file GOLD 5718-0E70-5346-11B8
/// @file
/// Brings volume, source and station back at every switch-on of the analog
/// supply.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "core/point.hpp"
#include "core/power_epoch.hpp"
#include "svc/analog_cycle.hpp"
#include "svc/playback_view.hpp"
#include "svc/resume_ramp.hpp"
#include "svc/resume_status.hpp"
#include "svc/source_resume.hpp"
#include "svc/tune_target_port.hpp"
#include "svc/volume_port.hpp"

namespace svc {

/// The step of the restore that failed and will be tried again.
enum class ResumeError : std::uint8_t { Volume, Source, Tune };

/// Everything the restore reads and drives. It can neither switch the
/// analog supply nor record a choice.
// uses-cert: stamp GOLD 12AD-C388-216C-5101
struct ResumePorts {
    const IPlaybackView& view;
    IVolume& volume;
    ISourceResume& source;
    ITuneTarget& tuner;
    const IAnalogCycle& analog;
    IResumeRamp& ramp;
};

/// Applies the start-up volume, then lets the source unmute, starts the
/// climb back to the saved volume and tunes. While volume or source fail,
/// the station is still tuned once: the radio does not wait for the DSP.
// uses-cert: stamp GOLD EB15-C5B7-D6E8-DC7C
class PlaybackResume final : public IResumeStatus {
public:
    /// The ports must outlive this.
    explicit PlaybackResume(ResumePorts ports);

    /// Does what is still to do; call it from the services loop. A failed
    /// step is reported and tried again after kResumeRetry. A tuner that is
    /// not ready is waited for without limit; a station refused or
    /// unanswered kResumeTuneAttempts times is given up (Failed). A tuner
    /// Busy with a scan is asked again kResumeBusyAttempts times in all;
    /// once it was, the station is rejoined, not tuned: the radio stays
    /// where the scan or the person left it.
    [[nodiscard]] std::expected<void, ResumeError>
    step(core::Instant<core::ms> now);

    /// The stage reached.
    [[nodiscard]] ResumeStage stage() const override;

private:
    /// What was tried of the station since the switch-on.
    // uses-cert: stamp GOLD 4E2F-9926-60DA-6331
    struct StationAttempts {
        /// Tunes refused or unanswered.
        std::uint8_t refusals{0};
        /// Busy answers: a scan held the radio.
        std::uint16_t scanWaits{0};
        /// Whether the tune ahead of the source worked.
        bool tunedAhead{false};
    };

    /// Starts over when the analog supply was switched on again.
    void followPowerCycle();

    /// True when there is work and no retry is being waited for.
    [[nodiscard]] bool due(core::Instant<core::ms> now) const;

    /// Runs the stages left, up to the first failure.
    [[nodiscard]] std::expected<void, ResumeError> advance();

    /// The start-up volume first; only then the source, which unmutes.
    [[nodiscard]] std::expected<void, ResumeError> restoreSource();

    /// Selects the source, or the last radio when it is unavailable.
    [[nodiscard]] std::expected<void, SourceResumeError> selectSource(
        AudioSource chosen);

    /// Tunes the last station once while the DSP part is still failing, so
    /// that the radio starts without the DSP; a refusal here is not counted.
    void tuneAhead();
    /// Asks the tuner for the last station; with none, the bottom of FM,
    /// so that the radio is always started and its check can pass on a
    /// radio never tuned. Rejoins it after a Busy answer, and counts those.
    [[nodiscard]] std::expected<void, TuneError> askTuner();
    /// Tunes the station to tune.
    [[nodiscard]] std::expected<void, ResumeError> restoreStation();

    /// Counts a tune the radio answered badly, and gives up at the limit
    /// of its kind.
    void countRefusal(TuneError error) noexcept;

    ResumePorts ports_;
    std::optional<core::PowerEpoch> epoch_;
    ResumeStage stage_{ResumeStage::WaitingAnalog};
    std::optional<core::Instant<core::ms>> failedAt_;
    StationAttempts attempts_{};
};

}  // namespace svc
