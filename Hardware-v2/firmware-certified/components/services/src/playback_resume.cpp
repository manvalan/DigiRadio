// uses-cert: stamp-file GOLD D14C-2B7F-DE10-F4C6
/// @file
/// The stages of the restore and their retries.

#include "svc/playback_resume.hpp"

#include <cstdint>
#include <expected>

#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"

namespace svc {

// uses-cert: stamp GOLD 9A8C-8991-E47A-A51D
PlaybackResume::PlaybackResume(ResumePorts ports) : ports_(ports) {}

std::expected<void, ResumeError>
// uses-cert: stamp GOLD 0417-0678-14F4-70B3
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

// uses-cert: stamp GOLD D05F-C95B-6F9C-82E7
ResumeStage PlaybackResume::stage() const { return stage_; }

// uses-cert: stamp GOLD 4009-D8F5-93BD-9073
void PlaybackResume::followPowerCycle()
{
    const core::PowerEpoch epoch = ports_.analog.powerEpoch();
    if (epoch_ == epoch) {
        return;
    }
    epoch_ = epoch;
    stage_ = ResumeStage::Source;
    failedAt_.reset();
}

// uses-cert: stamp GOLD 316D-F018-3C9C-7C76
bool PlaybackResume::due(core::Instant<core::ms> now) const
{
    return stage_ != ResumeStage::Done &&
           (!failedAt_ || now - *failedAt_ >= kResumeRetry);
}

// uses-cert: stamp GOLD 98E3-ED94-9C94-D496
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

// uses-cert: stamp GOLD 35F8-EE0C-5944-257B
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

// uses-cert: stamp GOLD DA72-8BBF-1B2C-2BFB
std::expected<void, SourceResumeError> PlaybackResume::selectSource(
    AudioSource chosen)
{
    const auto selected = ports_.source.select(chosen);
    if (selected || selected.error() != SourceResumeError::Unavailable) {
        return selected;
    }
    return ports_.source.select(ports_.source.lastRadio());
}

// uses-cert: stamp GOLD 4C3D-E098-EA4C-F744
std::expected<void, ResumeError> PlaybackResume::restoreStation()
{
    const auto station = ports_.view.current().lastStation();
    if (station && !ports_.tuner.tune(*station)) {
        return std::unexpected(ResumeError::Tune);
    }
    return {};
}

}  // namespace svc
