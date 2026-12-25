// uses-cert: stamp-file GOLD B46D-9FAB-4D51-9023
/// @file
/// The stages of the restore and their retries.

#include "svc/playback_resume.hpp"

#include <cstdint>
#include <expected>

#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"
#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD C15E-D0B6-A6C5-A466
PlaybackResume::PlaybackResume(ResumePorts ports) : ports_(ports) {}

std::expected<void, ResumeError>
// uses-cert: stamp GOLD 99A2-29E4-DD1C-D0B0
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

// uses-cert: stamp GOLD 1A9D-DF98-A334-169F
ResumeStage PlaybackResume::stage() const { return stage_; }

// uses-cert: stamp GOLD B4F8-8C43-4CB5-858D
void PlaybackResume::followPowerCycle()
{
    const core::PowerEpoch epoch = ports_.analog.powerEpoch();
    if (epoch_ == epoch) {
        return;
    }
    epoch_ = epoch;
    ports_.ramp.arm();
    stage_ = ResumeStage::Source;
    failedAt_.reset();
    refusals_ = 0;
    tunedAhead_ = false;
}

// uses-cert: stamp GOLD BE38-2D60-253F-2A9D
bool PlaybackResume::due(core::Instant<core::ms> now) const
{
    return stage_ != ResumeStage::Done && stage_ != ResumeStage::Failed &&
           (!failedAt_ || now - *failedAt_ >= kResumeRetry);
}

// uses-cert: stamp GOLD 852E-5C81-1C36-27FA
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

// uses-cert: stamp GOLD 6C70-782D-6453-05DC
void PlaybackResume::tuneAhead()
{
    if (tunedAhead_) {
        return;
    }
    tunedAhead_ = ports_.tuner.tune(stationToTune()).has_value();
}

// uses-cert: stamp GOLD 9B26-F78F-9A90-AEB1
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

// uses-cert: stamp GOLD 0FB0-B91B-B858-84D1
std::expected<void, SourceResumeError> PlaybackResume::selectSource(
    AudioSource chosen)
{
    const auto selected = ports_.source.select(chosen);
    if (selected || selected.error() != SourceResumeError::Unavailable) {
        return selected;
    }
    return ports_.source.select(ports_.source.lastRadio());
}

// uses-cert: stamp GOLD 7F6D-EE70-7141-D936
std::expected<void, ResumeError> PlaybackResume::restoreStation()
{
    const auto tuned = ports_.tuner.tune(stationToTune());
    if (!tuned) {
        countRefusal(tuned.error());
        return std::unexpected(ResumeError::Tune);
    }
    return {};
}

// uses-cert: stamp GOLD 956A-194E-6721-F9F1
TuneTarget PlaybackResume::stationToTune() const
{
    return ports_.view.current().lastStation().value_or(
        TuneTarget{kFmMin});
}

// uses-cert: stamp GOLD E4D0-7473-D448-B9B7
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
