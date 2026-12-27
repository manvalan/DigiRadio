// uses-cert: stamp-file GOLD ADD1-250F-5EF3-0C70
/// @file
/// An alarm that rings.

#include "svc/alarm_session.hpp"

#include "svc/alarm_ramp.hpp"
#include "svc/alarm_wake_constants.hpp"

namespace svc {

namespace {

/// How long an alarm rings; none for a station that stays on.
// uses-cert: stamp GOLD 0C6F-8301-0AE8-EE49
std::optional<core::Delay<core::ms>> lengthOf(const AlarmDuration& duration,
                                              AlarmVoice voice) noexcept
{
    if (duration.value() > AlarmDurationRange::kMin) {
        return core::convertTo<core::ms>(duration.value());
    }
    if (voice == AlarmVoice::Beep) {
        return kAlarmBeepMaxDuration;
    }
    return std::nullopt;
}

}  // namespace

// uses-cert: stamp GOLD 0E62-0EC8-BD98-35DE
AlarmSession::AlarmSession(const AlarmSound& sound, AlarmVoice voice,
                           core::Instant<core::ms> startedAt) noexcept
    : target_(sound.volume), fade_(sound.fadeIn), startedAt_(startedAt),
      length_(lengthOf(sound.duration, voice))
{
}

// uses-cert: stamp GOLD 6F73-88D0-3A24-319D
SessionStep AlarmSession::advance(
    core::Instant<core::ms> now) const noexcept
{
    if (over(now)) {
        return {SessionAction::Finished};
    }
    const core::VolumeLevel level =
        rampLevel(target_, now - startedAt_, fade_);
    if (sent_ == level) {
        return {};
    }
    return {SessionAction::SetVolume, level};
}

// uses-cert: stamp GOLD 075D-5930-B024-51A2
bool AlarmSession::over(core::Instant<core::ms> now) const noexcept
{
    return length_ && now - startedAt_ >= *length_;
}

// uses-cert: stamp GOLD B552-7B76-4007-B6AC
bool AlarmSession::arrived() const noexcept { return sent_ == target_; }

// uses-cert: stamp GOLD 4555-EC32-DB55-9966
void AlarmSession::confirm(core::VolumeLevel level) noexcept
{
    sent_ = level;
}

}  // namespace svc
