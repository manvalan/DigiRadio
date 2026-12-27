// uses-cert: stamp-file GOLD 7B69-3313-F875-4E4F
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

// uses-cert: stamp GOLD B2A8-187B-EA45-0962
PlaybackResume::PlaybackResume(ResumePorts ports) : ports_(ports) {}

std::expected<void, ResumeError>
// uses-cert: stamp GOLD 7544-4D08-1294-6793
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

// uses-cert: stamp GOLD 6C39-0C9A-2F7D-6D7E
ResumeStage PlaybackResume::stage() const { return stage_; }

// uses-cert: stamp GOLD 72FA-3772-C76D-1574
void PlaybackResume::followPowerCycle()
{
    const core::PowerEpoch epoch = ports_.analog.powerEpoch();
    if (epoch_ == epoch) {
        return;
    }
    epoch_ = epoch;
    ports_.ramp.arm();
    // The cause comes with the epoch, in one read: never a new power-up
    // with the cause of the one before.
    stage_ = epoch.poweredBy() == core::PoweredBy::Alarm
                 ? ResumeStage::StartupVolume
                 : ResumeStage::Source;
    failedAt_.reset();
    refusals_ = 0;
    tunedAhead_ = false;
}

// uses-cert: stamp GOLD 4411-415B-5EB4-A7CF
bool PlaybackResume::due(core::Instant<core::ms> now) const
{
    return stage_ != ResumeStage::Done && stage_ != ResumeStage::Failed &&
           (!failedAt_ || now - *failedAt_ >= kResumeRetry);
}

// uses-cert: stamp GOLD A9C9-E0E8-42A6-14D5
std::expected<void, ResumeError> PlaybackResume::advance()
{
    if (stage_ == ResumeStage::StartupVolume) {
        return restoreStartupVolume();
    }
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

// uses-cert: stamp GOLD F97F-FA43-3C85-D107
void PlaybackResume::tuneAhead()
{
    if (tunedAhead_) {
        return;
    }
    const TuneTarget station = stationToTune(ports_.view.current());
    tunedAhead_ = ports_.tuner.tune(station).has_value();
}

// uses-cert: stamp GOLD E1CA-7198-4C0E-5B29
std::expected<void, ResumeError> PlaybackResume::restoreStartupVolume()
{
    const PlaybackState chosen = ports_.view.current();
    if (!ports_.volume.setVolume(chosen.atStartupVolume().volume())) {
        return std::unexpected(ResumeError::Volume);
    }
    // No ramp: the alarm sets its own volume from here.
    stage_ = ResumeStage::Done;
    return {};
}

// uses-cert: stamp GOLD 0C0F-6DE9-E515-64D9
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

// uses-cert: stamp GOLD 7B46-6DFA-0186-302F
std::expected<void, SourceResumeError> PlaybackResume::selectSource(
    AudioSource chosen)
{
    const auto selected = ports_.source.select(chosen);
    if (selected || selected.error() != SourceResumeError::Unavailable) {
        return selected;
    }
    return ports_.source.select(ports_.source.lastRadio());
}

// uses-cert: stamp GOLD 8F22-59FA-0F6A-1367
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

// uses-cert: stamp GOLD 53AD-46C3-739D-C532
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
