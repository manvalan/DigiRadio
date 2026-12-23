// uses-cert: stamp-file GOLD 8B3E-EEBD-A1B4-0653
/// @file
/// The stages of the restore and their retries.

#include "svc/playback_resume.hpp"

#include <cstdint>
#include <expected>

#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"
#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 42FD-51B6-FFA4-1D4D
PlaybackResume::PlaybackResume(ResumePorts ports) : ports_(ports) {}

std::expected<void, ResumeError>
// uses-cert: stamp GOLD 7D0B-7D48-5664-D5F2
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

// uses-cert: stamp GOLD 0A95-4490-CF55-C3C0
ResumeStage PlaybackResume::stage() const { return stage_; }

// uses-cert: stamp GOLD 3E83-5EFB-554D-4683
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

// uses-cert: stamp GOLD 7F99-FEAA-C3F7-BFD5
bool PlaybackResume::due(core::Instant<core::ms> now) const
{
    return stage_ != ResumeStage::Done && stage_ != ResumeStage::Failed &&
           (!failedAt_ || now - *failedAt_ >= kResumeRetry);
}

// uses-cert: stamp GOLD C591-9DF4-1D33-93E7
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

// uses-cert: stamp GOLD 4F17-65DE-4CF9-664C
void PlaybackResume::tuneAhead()
{
    if (tunedAhead_) {
        return;
    }
    tunedAhead_ = ports_.tuner.tune(stationToTune()).has_value();
}

// uses-cert: stamp GOLD 7E39-0C2D-ED7D-09A8
std::expected<void, ResumeError> PlaybackResume::restoreSource()
{
    const PlaybackState chosen = ports_.view.current();
    if (!ports_.volume.setVolume(chosen.atStartupVolume().volume())) {
        return std::unexpected(ResumeError::Volume);
    }
    if (!ports_.source.sync() || !selectSource(chosen.source())) {
        return std::unexpected(ResumeError::Source);
    }
    return {};
}

// uses-cert: stamp GOLD 9D62-8301-AD26-1264
std::expected<void, SourceResumeError> PlaybackResume::selectSource(
    AudioSource chosen)
{
    const auto selected = ports_.source.select(chosen);
    if (selected || selected.error() != SourceResumeError::Unavailable) {
        return selected;
    }
    return ports_.source.select(ports_.source.lastRadio());
}

// uses-cert: stamp GOLD 2E50-DD0F-5D72-30CB
std::expected<void, ResumeError> PlaybackResume::restoreStation()
{
    const auto tuned = ports_.tuner.tune(stationToTune());
    if (!tuned) {
        countRefusal(tuned.error());
        return std::unexpected(ResumeError::Tune);
    }
    return {};
}

// uses-cert: stamp GOLD 2613-CA8C-44B6-3BD9
TuneTarget PlaybackResume::stationToTune() const
{
    return ports_.view.current().lastStation().value_or(
        TuneTarget{kFmMin});
}

// uses-cert: stamp GOLD 3A7B-C88C-38CC-95E9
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
