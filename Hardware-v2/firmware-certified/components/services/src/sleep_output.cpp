// uses-cert: stamp-file GOLD 5AE2-785F-2823-F1F9
/// @file
/// The commands of a sleep.

#include "svc/sleep_output.hpp"

namespace svc {

// uses-cert: stamp GOLD 93A5-0113-4F3C-0873
SleepOutput::SleepOutput(IVolume& volume, IStandby& standby,
                         const IAnalogStatus& analog,
                         const IPlaybackView& view) noexcept
    : volume_(volume), standby_(standby), analog_(analog), view_(view)
{
}

// uses-cert: stamp GOLD EE60-461F-8A4C-A693
std::expected<void, SleepOutputError> SleepOutput::fade(FadeProgress progress)
{
    if (!powered()) {
        return {};
    }
    const core::VolumeLevel chosen = view_.current().volume();
    const core::VolumeLevel wanted = fadedVolume(chosen, progress);
    if (wanted == faded_.value_or(chosen)) {
        return {};
    }
    return set(wanted).transform([this, wanted] { faded_ = wanted; });
}

// uses-cert: stamp GOLD 8900-0F5C-E636-BF50
std::expected<void, SleepOutputError> SleepOutput::restore()
{
    faded_.reset();
    if (!powered()) {
        return {};
    }
    return set(view_.current().volume());
}

// uses-cert: stamp GOLD 8FAA-5A7B-744E-FD06
std::expected<void, SleepOutputError> SleepOutput::resume()
{
    if (!powered()) {
        return {};
    }
    const auto restored = restore();
    if (!restored) {
        return restored;
    }
    if (!standby_.leave()) {
        return std::unexpected(SleepOutputError::StandbyFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 8616-05EA-221E-9376
bool SleepOutput::powered() const { return analog_.analogOn(); }

// uses-cert: stamp GOLD 8DBB-6A3B-F779-7D87
std::expected<void, SleepOutputError> SleepOutput::set(
    core::VolumeLevel volume)
{
    if (!volume_.setVolume(volume)) {
        return std::unexpected(SleepOutputError::VolumeFailed);
    }
    return {};
}

}  // namespace svc
