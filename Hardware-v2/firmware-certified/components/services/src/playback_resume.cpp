// uses-cert: stamp-file GOLD DF22-489A-A79E-6E2E
/// @file
/// The stages of the restore and their retries.

#include "svc/playback_resume.hpp"

#include <cstdint>
#include <expected>

#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"
#include "svc/station_constants.hpp"

namespace svc {

namespace {

/// The last station; with none, the bottom of FM, so that the radio is
/// always started and its check can pass on a radio never tuned.
// uses-cert: stamp GOLD 9446-7B10-F402-E4A3
TuneTarget stationToTune(const PlaybackState& state)
{
    return state.lastStation().value_or(TuneTarget{kFmMin});
}

}  // namespace

// uses-cert: stamp GOLD C72D-143C-1F43-8659
PlaybackResume::PlaybackResume(ResumePorts ports) : ports_(ports) {}

std::expected<void, ResumeError>
// uses-cert: stamp GOLD 91B7-877F-3318-F61D
PlaybackResume::step(core::Instant<core::ms> now) {
    if (!ports_.analog.analogOn()) {
        epoch_.reset();
        ports_.ramp.arm();
        stage_ = ResumeStage::WaitingAnalog;
        return {};
    }
    followPowerCycle();
    if (!due(now)) {
        return {};
    }
    const auto advanced = advance();
    failedAt_.reset();
    if (!advanced) {
        failedAt_ = now;
    }
    return advanced;
}

// uses-cert: stamp GOLD D266-FBE3-6F8E-0978
ResumeStage PlaybackResume::stage() const { return stage_; }

// uses-cert: stamp GOLD C776-D81D-090F-670E
void PlaybackResume::followPowerCycle()
{
    const core::PowerEpoch epoch = ports_.analog.powerEpoch();
    if (epoch_ == epoch) {
        return;
    }
    epoch_ = epoch;
    // Arming moves nothing: the ramp climbs only on start(), which an
    // alarm's power-up never reaches, and the alarm cancels it anyway.
    ports_.ramp.arm();
    // The cause comes with the epoch, in one read: never a new power-up
    // with the cause of the one before. After an alarm's the volume, the
    // source and the station are the alarm's: a write here could raise the
    // volume above the alarm's climb (D's R1 on PR 350).
    stage_ = epoch.poweredBy() == core::PoweredBy::Alarm
                 ? ResumeStage::Done
                 : ResumeStage::Source;
    failedAt_.reset();
    refusals_ = 0;
    tunedAhead_ = false;
}

// uses-cert: stamp GOLD CCB0-9244-FA0E-A883
bool PlaybackResume::due(core::Instant<core::ms> now) const
{
    return stage_ != ResumeStage::Done && stage_ != ResumeStage::Failed &&
           (!failedAt_ || now - *failedAt_ >= kResumeRetry);
}

// uses-cert: stamp GOLD 1AB4-2653-5A91-55F9
std::expected<void, ResumeError> PlaybackResume::advance()
{
    if (stage_ == ResumeStage::Source) {
        const auto restored = restoreSource();
        if (!restored) {
            tuneAhead();
            return restored;
        }
        stage_ = ResumeStage::Station;
        ports_.ramp.start(ports_.view.current().volume());
    }
    const auto tuned = restoreStation();
    if (tuned) {
        stage_ = ResumeStage::Done;
    }
    return tuned;
}

// uses-cert: stamp GOLD 76E7-237F-1AE8-6F93
void PlaybackResume::tuneAhead()
{
    if (tunedAhead_) {
        return;
    }
    const TuneTarget station = stationToTune(ports_.view.current());
    tunedAhead_ = ports_.tuner.tune(station).has_value();
}

// uses-cert: stamp GOLD 69FC-438B-40F9-D687
std::expected<void, ResumeError> PlaybackResume::restoreSource()
{
    const PlaybackState chosen = ports_.view.current();
    if (!ports_.volume.setVolume(chosen.atStartupVolume().volume())) {
        return std::unexpected(ResumeError::Volume);
    }
    // The saved source before the sync, which would open the radio first.
    if (!selectSource(chosen.source()) || !ports_.source.sync()) {
        return std::unexpected(ResumeError::Source);
    }
    return {};
}

// uses-cert: stamp GOLD BB6D-0583-A949-3F3F
std::expected<void, SourceResumeError> PlaybackResume::selectSource(
    AudioSource chosen)
{
    const auto selected = ports_.source.select(chosen);
    if (selected || selected.error() != SourceResumeError::Unavailable) {
        return selected;
    }
    return ports_.source.select(ports_.source.lastRadio());
}

// uses-cert: stamp GOLD DD0A-625E-93A9-042E
std::expected<void, ResumeError> PlaybackResume::restoreStation()
{
    const auto tuned =
        ports_.tuner.tune(stationToTune(ports_.view.current()));
    if (!tuned) {
        countRefusal(tuned.error());
        return std::unexpected(ResumeError::Tune);
    }
    return {};
}

// uses-cert: stamp GOLD 64FA-0C41-CBF4-92EF
void PlaybackResume::countRefusal(TuneError error) noexcept
{
    if (error == TuneError::NotReady || error == TuneError::AnalogOff) {
        return;
    }
    ++refusals_;
    if (refusals_ >= kResumeTuneAttempts) {
        stage_ = ResumeStage::Failed;
    }
}

}  // namespace svc
