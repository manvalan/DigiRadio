// uses-cert: stamp-file GOLD B8D8-2228-4854-1510
/// @file
/// The stages of the restore and their retries.

#include "svc/playback_resume.hpp"

#include <cstdint>
#include <expected>

#include "svc/playback_constants.hpp"
#include "svc/playback_state.hpp"

namespace svc {

// uses-cert: stamp GOLD 0414-D4C7-C404-F4B5
PlaybackResume::PlaybackResume(ResumePorts ports) : ports_(ports) {}

// uses-cert: stamp GOLD 534C-6E80-94D9-0879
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

// uses-cert: stamp GOLD 4305-B46B-E5D8-2619
ResumeStage PlaybackResume::stage() const { return stage_; }

// uses-cert: stamp GOLD 5FCA-F1B0-48C0-C516
void PlaybackResume::followPowerCycle()
{
    const std::uint32_t cycle = ports_.analog.powerCycles();
    if (cycle_ == cycle) {
        return;
    }
    cycle_ = cycle;
    stage_ = ResumeStage::Source;
    failedAtMs_.reset();
}

// uses-cert: stamp GOLD 3FC7-E5E5-5923-37A9
bool PlaybackResume::due(std::uint32_t nowMs) const
{
    // Unsigned subtraction stays right when the counter wraps.
    return stage_ != ResumeStage::Done &&
           (!failedAtMs_ || nowMs - *failedAtMs_ >= kResumeRetryMs);
}

// uses-cert: stamp GOLD 330E-7517-8239-E6C5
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

// uses-cert: stamp GOLD F534-E3EC-43FA-39D0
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

// uses-cert: stamp GOLD 3065-3D65-AC20-2C45
std::expected<void, SourceResumeError> PlaybackResume::selectSource(
    AudioSource chosen)
{
    const auto selected = ports_.source.select(chosen);
    if (selected || selected.error() != SourceResumeError::Unavailable) {
        return selected;
    }
    return ports_.source.select(ports_.source.lastRadio());
}

// uses-cert: stamp GOLD 809D-B650-511E-38A3
std::expected<void, ResumeError> PlaybackResume::restoreStation()
{
    const auto station = ports_.view.current().lastStation();
    if (station && !ports_.tuner.tune(*station)) {
        return std::unexpected(ResumeError::Tune);
    }
    return {};
}

}  // namespace svc
