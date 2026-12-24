// uses-cert: stamp-file GOLD 2C12-28FC-CADE-7E59
/// @file
/// The commands of a sleep.

#include "svc/sleep_output.hpp"

namespace svc {

// uses-cert: stamp GOLD B08C-0294-D8AA-AEF3
SleepOutput::SleepOutput(IVolume& volume, IStandby& standby,
                         const IAnalogStatus& analog,
                         const IPlaybackView& view) noexcept
    : volume_(volume), standby_(standby), analog_(analog), view_(view)
{
}

// uses-cert: stamp GOLD 728D-F315-85D9-68EB
std::expected<void, SleepOutputError> SleepOutput::fade(FadeProgress progress)
{
    if (!powered()) {
        return {};
    }
    return set(fadedVolume(view_.current().volume(), progress));
}

// uses-cert: stamp GOLD C3AA-A1DE-3A48-6039
std::expected<void, SleepOutputError> SleepOutput::restore()
{
    if (!powered()) {
        return {};
    }
    return set(view_.current().volume());
}

// uses-cert: stamp GOLD 360C-48EF-23BD-304E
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

// uses-cert: stamp GOLD EFA1-05EC-40FF-E44F
bool SleepOutput::powered() const { return analog_.analogOn(); }

// uses-cert: stamp GOLD 77BF-9374-40AB-31C5
std::expected<void, SleepOutputError> SleepOutput::set(
    core::VolumeLevel volume)
{
    if (!volume_.setVolume(volume)) {
        return std::unexpected(SleepOutputError::VolumeFailed);
    }
    return {};
}

}  // namespace svc
