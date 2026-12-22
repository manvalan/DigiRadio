// uses-cert: stamp-file GOLD 9387-BD80-F13C-3576
/// @file
/// The stages of the restore and their retries.

#include "svc/playback_resume.hpp"

#include <cstdint>
#include <expected>

#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"

namespace svc {

// uses-cert: stamp GOLD 99C7-266A-4060-5621
PlaybackResume::PlaybackResume(ResumePorts ports) : ports_(ports) {}

std::expected<void, ResumeError>
// uses-cert: stamp GOLD 3030-D5A8-D247-A1F1
PlaybackResume::step(core::Instant<core::ms> now) {
    if (!ports_.analog.analogOn()) {
        epoch_.reset();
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

// uses-cert: stamp GOLD BAF5-248E-96F3-642B
ResumeStage PlaybackResume::stage() const { return stage_; }

// uses-cert: stamp GOLD 7335-2AAD-0B67-9449
void PlaybackResume::followPowerCycle()
{
    const core::PowerEpoch epoch = ports_.analog.powerEpoch();
    if (epoch_ == epoch) {
        return;
    }
    epoch_ = epoch;
    stage_ = ResumeStage::Source;
    failedAt_.reset();
    refusals_ = 0;
}

// uses-cert: stamp GOLD 8F6B-B213-5256-825A
bool PlaybackResume::due(core::Instant<core::ms> now) const
{
    return stage_ != ResumeStage::Done && stage_ != ResumeStage::Failed &&
           (!failedAt_ || now - *failedAt_ >= kResumeRetry);
}

// uses-cert: stamp GOLD 4D99-9360-6A08-10C0
std::expected<void, ResumeError> PlaybackResume::advance()
{
    if (stage_ == ResumeStage::Source) {
        const auto restored = restoreSource();
        if (!restored) {
            return restored;
        }
        stage_ = ResumeStage::Station;
    }
    const auto tuned = restoreStation();
    if (tuned) {
        stage_ = ResumeStage::Done;
    }
    return tuned;
}

// uses-cert: stamp GOLD 8FBC-8D65-F6FE-3491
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

// uses-cert: stamp GOLD 02C3-2EB4-02A9-35E3
std::expected<void, SourceResumeError> PlaybackResume::selectSource(
    AudioSource chosen)
{
    const auto selected = ports_.source.select(chosen);
    if (selected || selected.error() != SourceResumeError::Unavailable) {
        return selected;
    }
    return ports_.source.select(ports_.source.lastRadio());
}

// uses-cert: stamp GOLD 23CD-10A3-E9A9-33A5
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

// uses-cert: stamp GOLD 348B-409A-9EC1-066F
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
