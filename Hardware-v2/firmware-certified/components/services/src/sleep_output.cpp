// uses-cert: stamp-file GOLD C349-44A8-0F81-22C4
/// @file
/// The commands of a sleep.

#include "svc/sleep_output.hpp"

namespace svc {

// uses-cert: stamp GOLD CF39-0333-04CE-D64A
SleepOutput::SleepOutput(IVolume& volume, IStandby& standby,
                         const IAnalogStatus& analog,
                         const IPlaybackView& view) noexcept
    : volume_(volume), standby_(standby), analog_(analog), view_(view)
{
}

// uses-cert: stamp GOLD 5AEC-3861-E202-B194
std::expected<void, SleepOutputError> SleepOutput::fade(FadeProgress progress)
{
    if (!powered()) {
        return {};
    }
    return set(fadedVolume(view_.current().volume(), progress));
}

// uses-cert: stamp GOLD 9C8E-E423-E37F-4B2F
std::expected<void, SleepOutputError> SleepOutput::restore()
{
    if (!powered()) {
        return {};
    }
    return set(view_.current().volume());
}

// uses-cert: stamp GOLD 71F9-E31F-3FDB-D7CB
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

// uses-cert: stamp GOLD 51EB-91CD-9593-6D69
bool SleepOutput::powered() const { return analog_.analogOn(); }

// uses-cert: stamp GOLD 1EF1-323D-9B7D-07D0
std::expected<void, SleepOutputError> SleepOutput::set(
    core::VolumeLevel volume)
{
    if (!volume_.setVolume(volume)) {
        return std::unexpected(SleepOutputError::VolumeFailed);
    }
    return {};
}

}  // namespace svc
