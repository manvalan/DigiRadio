// uses-cert: stamp-file GOLD E920-868C-15A8-A934
/// @file
/// The commands of a sleep.

#include "svc/sleep_output.hpp"

namespace svc {

// uses-cert: stamp GOLD 4E5B-F4C6-0561-E955
SleepOutput::SleepOutput(IVolume& volume, IStandby& standby,
                         const IAnalogStatus& analog,
                         const IPlaybackView& view) noexcept
    : volume_(volume), standby_(standby), analog_(analog), view_(view)
{
}

// uses-cert: stamp GOLD 345E-1EB1-1546-BD99
std::expected<void, SleepOutputError> SleepOutput::fade(FadeProgress progress)
{
    if (!powered()) {
        return {};
    }
    return set(fadedVolume(view_.current().volume(), progress));
}

// uses-cert: stamp GOLD 8B50-4D6D-6417-BACB
std::expected<SilenceOutcome, SleepOutputError> SleepOutput::silence()
{
    if (!powered()) {
        return SilenceOutcome::AnalogOff;
    }
    if (!standby_.enter()) {
        return std::unexpected(SleepOutputError::StandbyFailed);
    }
    return set(view_.current().volume()).transform([] {
        return SilenceOutcome::Silenced;
    });
}

// uses-cert: stamp GOLD FB7F-41D1-E264-50F2
std::expected<void, SleepOutputError> SleepOutput::resume()
{
    if (!powered()) {
        return {};
    }
    const auto restored = set(view_.current().volume());
    if (!restored) {
        return restored;
    }
    if (!standby_.leave()) {
        return std::unexpected(SleepOutputError::StandbyFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 9B1C-6012-C361-9092
bool SleepOutput::powered() const { return analog_.analogOn(); }

// uses-cert: stamp GOLD 0B93-9FE7-D8C8-27C3
std::expected<void, SleepOutputError> SleepOutput::set(
    core::VolumeLevel volume)
{
    if (!volume_.setVolume(volume)) {
        return std::unexpected(SleepOutputError::VolumeFailed);
    }
    return {};
}

}  // namespace svc
