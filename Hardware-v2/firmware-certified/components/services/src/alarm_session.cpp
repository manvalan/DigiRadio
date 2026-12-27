// uses-cert: stamp-file GOLD 7C85-097A-2AE4-49E8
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

// uses-cert: stamp GOLD 5C47-109D-8F9F-B2AA
AlarmSession::AlarmSession(const AlarmSound& sound, AlarmVoice voice,
                           core::Instant<core::ms> startedAt) noexcept
    : target_(sound.volume), fade_(sound.fadeIn), startedAt_(startedAt),
      length_(lengthOf(sound.duration, voice))
{
}

// uses-cert: stamp GOLD E2A5-797E-69AA-E6F2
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

// uses-cert: stamp GOLD DDF7-1281-E216-4BFF
bool AlarmSession::over(core::Instant<core::ms> now) const noexcept
{
    return length_ && now - startedAt_ >= *length_;
}

// uses-cert: stamp GOLD 21E1-C14F-2DFC-B4CE
void AlarmSession::confirm(core::VolumeLevel level) noexcept
{
    sent_ = level;
}

}  // namespace svc
