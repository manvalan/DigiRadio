// uses-cert: stamp-file GOLD B7D6-B1EA-FD8F-C25B
/// @file
/// Values of the tests of the ringing alarm.
#pragma once

#include "core/quantity.hpp"
#include "core/unit_ranges.hpp"
#include "core/units.hpp"
#include "svc/minute_unit.hpp"

namespace alarm_test {

/// The volume the fade-in starts from.
inline constexpr core::VolumeLevel kRampStartLevel =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-450});

/// The volume of the alarm, the middle of its fade and a volume below the
/// start of the ramp.
inline constexpr core::VolumeLevel kTargetLevel =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-300});
inline constexpr core::VolumeLevel kHalfWayLevel =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-380});
inline constexpr core::VolumeLevel kLowTargetLevel =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-600});

/// Fades of the alarms of the tests.
inline constexpr core::Delay<core::s> kShortFade{30};
inline constexpr core::Delay<core::s> kLongFade{300};
inline constexpr core::Delay<core::s> kNoFade{0};

/// Durations of the alarms of the tests.
inline constexpr core::Delay<svc::minute> kOneMinute{1};
inline constexpr core::Delay<svc::minute> kForever{0};

/// Times since the sound started.
inline constexpr core::Delay<core::ms> kAtOnce{0};
inline constexpr core::Delay<core::ms> kHalfFade{15000};
inline constexpr core::Delay<core::ms> kFullFade{30000};
inline constexpr core::Delay<core::ms> kEndOfMinute{60000};
inline constexpr core::Delay<core::ms> kJustBeforeMinute{59999};
inline constexpr core::Delay<core::ms> kEndOfBeep{600000};
inline constexpr core::Delay<core::ms> kJustBeforeBeepEnd{599999};
inline constexpr core::Delay<core::ms> kADayLater{86400000};

/// The step between two looks at a ramp.
inline constexpr core::Delay<core::ms> kRampStep{500};

/// The instant the sound of the tests starts.
inline constexpr core::Delay<core::ms> kSoundStart{5000};

}  // namespace alarm_test
