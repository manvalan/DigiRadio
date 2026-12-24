// uses-cert: stamp-file GOLD 7E2E-3914-E26A-54D1
/// @file
/// The commands of a sleep.

#include "svc/sleep_output.hpp"

namespace svc {

// uses-cert: stamp GOLD 8154-E057-98B1-BE41
SleepOutput::SleepOutput(IVolume& volume, IStandby& standby,
                         const IAnalogStatus& analog,
                         const IPlaybackView& view) noexcept
    : volume_(volume), standby_(standby), analog_(analog), view_(view)
{
}

// uses-cert: stamp GOLD 5C6D-1B3B-9801-EEE7
std::expected<void, SleepOutputError> SleepOutput::fade(FadeProgress progress)
{
    if (!powered()) {
        return {};
    }
    return set(fadedVolume(view_.current().volume(), progress));
}

// uses-cert: stamp GOLD C732-824A-A86C-1CAA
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

// uses-cert: stamp GOLD F595-2491-C305-18F6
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

// uses-cert: stamp GOLD 1978-C733-C6D1-DE75
bool SleepOutput::powered() const { return analog_.analogOn(); }

// uses-cert: stamp GOLD E3C1-F418-4231-2780
std::expected<void, SleepOutputError> SleepOutput::set(
    core::VolumeLevel volume)
{
    if (!volume_.setVolume(volume)) {
        return std::unexpected(SleepOutputError::VolumeFailed);
    }
    return {};
}

}  // namespace svc
