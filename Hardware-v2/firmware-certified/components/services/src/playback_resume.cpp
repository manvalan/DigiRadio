// uses-cert: stamp-file GOLD 7EEB-22EB-407C-4DD5
/// @file
/// The stages of the restore and their retries.

#include "svc/playback_resume.hpp"

#include <cstdint>
#include <expected>

#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"
#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 7BDD-1331-C0CF-33C9
PlaybackResume::PlaybackResume(ResumePorts ports) : ports_(ports) {}

std::expected<void, ResumeError>
// uses-cert: stamp GOLD 438E-9146-961C-205B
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

// uses-cert: stamp GOLD 4F36-9A67-05EA-AF6E
ResumeStage PlaybackResume::stage() const { return stage_; }

// uses-cert: stamp GOLD 92E6-EE1D-FF6F-E83F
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
    attempts_ = {};
}

// uses-cert: stamp GOLD 1E10-5737-3580-41C7
bool PlaybackResume::due(core::Instant<core::ms> now) const
{
    return stage_ != ResumeStage::Done && stage_ != ResumeStage::Failed &&
           (!failedAt_ || now - *failedAt_ >= kResumeRetry);
}

// uses-cert: stamp GOLD E519-74EB-BCCF-7A6E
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

// uses-cert: stamp GOLD DA04-A8AA-C11C-DF2C
void PlaybackResume::tuneAhead()
{
    if (attempts_.tunedAhead) {
        return;
    }
    attempts_.tunedAhead = askTuner().has_value();
}

// uses-cert: stamp GOLD 237E-2E3B-F962-E2FC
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

// uses-cert: stamp GOLD DE19-B42B-1126-D99D
std::expected<void, SourceResumeError> PlaybackResume::selectSource(
    AudioSource chosen)
{
    const auto selected = ports_.source.select(chosen);
    if (selected || selected.error() != SourceResumeError::Unavailable) {
        return selected;
    }
    return ports_.source.select(ports_.source.lastRadio());
}

// uses-cert: stamp GOLD 6872-3533-ACC2-91AF
std::expected<void, ResumeError> PlaybackResume::restoreStation()
{
    const auto tuned = askTuner();
    if (!tuned) {
        countRefusal(tuned.error());
        return std::unexpected(ResumeError::Tune);
    }
    return {};
}

// uses-cert: stamp GOLD 2002-F1D0-22D3-45F8
std::expected<void, TuneError> PlaybackResume::askTuner()
{
    const TuneTarget station =
        ports_.view.current().lastStation().value_or(TuneTarget{kFmMin});
    const auto asked = attempts_.scanWaits == 0
                           ? ports_.tuner.tune(station)
                           : ports_.tuner.rejoin(station);
    if (!asked && asked.error() == TuneError::Busy) {
        ++attempts_.scanWaits;
    }
    return asked;
}

// uses-cert: stamp GOLD 3492-B2B1-E184-80CD
void PlaybackResume::countRefusal(TuneError error) noexcept
{
    if (error == TuneError::NotReady || error == TuneError::AnalogOff) {
        return;
    }
    if (error == TuneError::Busy) {
        if (attempts_.scanWaits >= kResumeBusyAttempts) {
            stage_ = ResumeStage::Failed;
        }
        return;
    }
    ++attempts_.refusals;
    if (attempts_.refusals >= kResumeTuneAttempts) {
        stage_ = ResumeStage::Failed;
    }
}

}  // namespace svc
