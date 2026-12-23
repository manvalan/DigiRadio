// uses-cert: stamp-file GOLD 4754-E002-4796-FFD0
/// @file
/// The stages of the restore and their retries.

#include "svc/playback_resume.hpp"

#include <cstdint>
#include <expected>

#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"

namespace svc {

// uses-cert: stamp GOLD 2E98-9B52-347E-158E
PlaybackResume::PlaybackResume(ResumePorts ports) : ports_(ports) {}

std::expected<void, ResumeError>
// uses-cert: stamp GOLD AEE3-F66D-9996-522A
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

// uses-cert: stamp GOLD 71C9-03D0-A49B-19BA
ResumeStage PlaybackResume::stage() const { return stage_; }

// uses-cert: stamp GOLD F0D2-B9BB-2F68-A197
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

// uses-cert: stamp GOLD 83FE-54EE-3D82-A4E5
bool PlaybackResume::due(core::Instant<core::ms> now) const
{
    return stage_ != ResumeStage::Done && stage_ != ResumeStage::Failed &&
           (!failedAt_ || now - *failedAt_ >= kResumeRetry);
}

// uses-cert: stamp GOLD 24EA-D8B0-18F0-D295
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

// uses-cert: stamp GOLD E7AF-42D5-27A6-BBCA
void PlaybackResume::tuneAhead()
{
    const auto station = ports_.view.current().lastStation();
    if (tunedAhead_ || !station) {
        return;
    }
    tunedAhead_ = ports_.tuner.tune(*station).has_value();
}

// uses-cert: stamp GOLD 599C-3667-5E9F-3778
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

// uses-cert: stamp GOLD 5509-93EE-BCC7-2639
std::expected<void, SourceResumeError> PlaybackResume::selectSource(
    AudioSource chosen)
{
    const auto selected = ports_.source.select(chosen);
    if (selected || selected.error() != SourceResumeError::Unavailable) {
        return selected;
    }
    return ports_.source.select(ports_.source.lastRadio());
}

// uses-cert: stamp GOLD B4EC-80A8-A968-771F
std::expected<void, ResumeError> PlaybackResume::restoreStation()
{
    const auto station = ports_.view.current().lastStation();
    if (!station) {
        return {};
    }
    const auto tuned = ports_.tuner.tune(*station);
    if (!tuned) {
        countRefusal(tuned.error());
        return std::unexpected(ResumeError::Tune);
    }
    return {};
}

// uses-cert: stamp GOLD 4A2F-12F6-8870-C6F4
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
