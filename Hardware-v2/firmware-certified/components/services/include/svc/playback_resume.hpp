// uses-cert: stamp-file GOLD 7ADF-AB3C-FBC2-1AAE
/// @file
/// Brings volume, source and station back at every switch-on of the analog
/// supply.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "core/power_epoch.hpp"
#include "svc/analog_cycle.hpp"
#include "svc/playback_view.hpp"
#include "svc/resume_status.hpp"
#include "svc/source_resume.hpp"
#include "svc/tune_target_port.hpp"
#include "svc/volume_port.hpp"

namespace svc {

/// The step of the restore that failed and will be tried again.
enum class ResumeError : std::uint8_t { Volume, Source, Tune };

/// Everything the restore reads and drives. It can neither switch the
/// analog supply nor record a choice.
// uses-cert: stamp GOLD B603-A4E6-1071-10F1
struct ResumePorts {
    const IPlaybackView& view;
    IVolume& volume;
    ISourceResume& source;
    ITuneTarget& tuner;
    const IAnalogCycle& analog;
};

/// Applies the start-up volume, then lets the source unmute, then tunes.
// uses-cert: stamp GOLD 9EB1-BC43-C7D9-8F8D
class PlaybackResume final : public IResumeStatus {
public:
    /// The ports must outlive this.
    explicit PlaybackResume(ResumePorts ports);

    /// Does what is still to do; call it from the services loop. A failed
    /// step is reported and tried again after kResumeRetryMs.
    [[nodiscard]] std::expected<void, ResumeError> step(std::uint32_t nowMs);

    /// The stage reached.
    [[nodiscard]] ResumeStage stage() const override;

private:
    /// Starts over when the analog supply was switched on again.
    void followPowerCycle();

    /// True when there is work and no retry is being waited for.
    [[nodiscard]] bool due(std::uint32_t nowMs) const;

    /// Runs the stages left, up to the first failure.
    [[nodiscard]] std::expected<void, ResumeError> advance();

    /// The start-up volume first; only then the source, which unmutes.
    [[nodiscard]] std::expected<void, ResumeError> restoreSource();

    /// Selects the source, or the last radio when it is unavailable.
    [[nodiscard]] std::expected<void, SourceResumeError> selectSource(
        AudioSource chosen);

    /// Tunes the last station, if there is one.
    [[nodiscard]] std::expected<void, ResumeError> restoreStation();

    ResumePorts ports_;
    std::optional<core::PowerEpoch> cycle_;
    ResumeStage stage_{ResumeStage::WaitingAnalog};
    std::optional<std::uint32_t> failedAtMs_;
};

}  // namespace svc
