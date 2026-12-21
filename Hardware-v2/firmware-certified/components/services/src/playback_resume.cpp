// uses-cert: stamp-file GOLD E665-588F-4EBD-3092
/// @file
/// The stages of the restore and their retries.

#include "svc/playback_resume.hpp"

#include <cstdint>
#include <expected>

#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"

namespace svc {

// uses-cert: stamp GOLD 41E5-AE2C-7572-BBF4
PlaybackResume::PlaybackResume(ResumePorts ports) : ports_(ports) {}

std::expected<void, ResumeError>
// uses-cert: stamp GOLD E5CF-6C9D-A0DC-8C9D
PlaybackResume::step(core::Instant<core::ms> now) {
    if (!ports_.analog.analogOn()) {
        cycle_.reset();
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

// uses-cert: stamp GOLD 002D-26A3-6171-1A7E
ResumeStage PlaybackResume::stage() const { return stage_; }

// uses-cert: stamp GOLD 8273-C834-75F0-3723
void PlaybackResume::followPowerCycle()
{
    const std::uint32_t cycle = ports_.analog.powerCycles();
    if (cycle_ == cycle) {
        return;
    }
    cycle_ = cycle;
    stage_ = ResumeStage::Source;
    failedAt_.reset();
}

// uses-cert: stamp GOLD 65CF-1F5E-47E9-6264
bool PlaybackResume::due(core::Instant<core::ms> now) const
{
    return stage_ != ResumeStage::Done &&
           (!failedAt_ || now - *failedAt_ >= kResumeRetry);
}

// uses-cert: stamp GOLD B152-14D7-5FD2-3EA5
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

// uses-cert: stamp GOLD F756-D6B9-485E-3926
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

// uses-cert: stamp GOLD 3DC6-6E3B-A731-FC45
std::expected<void, SourceResumeError> PlaybackResume::selectSource(
    AudioSource chosen)
{
    const auto selected = ports_.source.select(chosen);
    if (selected || selected.error() != SourceResumeError::Unavailable) {
        return selected;
    }
    return ports_.source.select(ports_.source.lastRadio());
}

// uses-cert: stamp GOLD 9F7C-3247-4C74-E9B1
std::expected<void, ResumeError> PlaybackResume::restoreStation()
{
    const auto station = ports_.view.current().lastStation();
    if (station && !ports_.tuner.tune(*station)) {
        return std::unexpected(ResumeError::Tune);
    }
    return {};
}

}  // namespace svc
