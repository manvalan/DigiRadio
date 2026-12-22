// uses-cert: stamp-file GOLD 70CE-4CA1-3C96-DF19
/// @file
/// The stages of the restore and their retries.

#include "svc/playback_resume.hpp"

#include <cstdint>
#include <expected>

#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"

namespace svc {

// uses-cert: stamp GOLD 2783-E6DE-DB5E-0CA0
PlaybackResume::PlaybackResume(ResumePorts ports) : ports_(ports) {}

// uses-cert: stamp GOLD AEFB-26D9-C361-23B7
std::expected<void, ResumeError> PlaybackResume::step(std::uint32_t nowMs)
{
    if (!ports_.analog.analogOn()) {
        cycle_.reset();
        stage_ = ResumeStage::WaitingAnalog;
        return {};
    }
    followPowerCycle();
    if (!due(nowMs)) {
        return {};
    }
    const auto advanced = advance();
    failedAtMs_.reset();
    if (!advanced) {
        failedAtMs_ = nowMs;
    }
    return advanced;
}

// uses-cert: stamp GOLD 33F5-48D5-B44A-C3A3
ResumeStage PlaybackResume::stage() const { return stage_; }

// uses-cert: stamp GOLD 4344-29F5-991D-D389
void PlaybackResume::followPowerCycle()
{
    const core::PowerEpoch cycle = ports_.analog.powerCycles();
    if (cycle_ == cycle) {
        return;
    }
    cycle_ = cycle;
    stage_ = ResumeStage::Source;
    failedAtMs_.reset();
}

// uses-cert: stamp GOLD EB32-9936-0ADB-3BB8
bool PlaybackResume::due(std::uint32_t nowMs) const
{
    // Unsigned subtraction stays right when the counter wraps.
    return stage_ != ResumeStage::Done &&
           (!failedAtMs_ || nowMs - *failedAtMs_ >= kResumeRetryMs);
}

// uses-cert: stamp GOLD 4498-1146-E093-7140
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

// uses-cert: stamp GOLD 2602-8BD2-D1AF-49FA
std::expected<void, ResumeError> PlaybackResume::restoreSource()
{
    const PlaybackState chosen = ports_.view.current();
    if (!ports_.volume.setVolume(chosen.atStartupVolume().volumeDb())) {
        return std::unexpected(ResumeError::Volume);
    }
    if (!ports_.source.sync() || !selectSource(chosen.source())) {
        return std::unexpected(ResumeError::Source);
    }
    return {};
}

// uses-cert: stamp GOLD 5A2E-8A79-CD9C-1745
std::expected<void, SourceResumeError> PlaybackResume::selectSource(
    AudioSource chosen)
{
    const auto selected = ports_.source.select(chosen);
    if (selected || selected.error() != SourceResumeError::Unavailable) {
        return selected;
    }
    return ports_.source.select(ports_.source.lastRadio());
}

// uses-cert: stamp GOLD 8E9F-ED03-F256-4BD7
std::expected<void, ResumeError> PlaybackResume::restoreStation()
{
    const auto station = ports_.view.current().lastStation();
    if (station && !ports_.tuner.tune(*station)) {
        return std::unexpected(ResumeError::Tune);
    }
    return {};
}

}  // namespace svc
