// uses-cert: stamp-file GOLD FD5E-5B30-C374-7BD0
/// @file
/// Values used by the tests of the sleep timer.
#pragma once

#include <cstddef>

#include "core/point.hpp"
#include "core/units.hpp"
#include "svc/sleep_messages.hpp"
#include "svc/sleep_timer.hpp"

namespace svc_test {

/// Time of the start.
constexpr core::Instant<core::ms> kStartMs{core::Delay<core::ms>{1000}};

/// No sleep at all, and one minute more than the longest.
constexpr core::Delay<svc::minute> kNoMinutes{0};
constexpr core::Delay<svc::minute> kTooManyMinutes{721};
/// The longest timer the legacy API accepted (minutes 0..720).
constexpr core::Delay<svc::minute> kLegacyLongestMinutes{720};

/// The shortest sleep, two minutes and the longest.
constexpr svc::SleepMinutes kShortestSleep =
    svc::SleepMinutes::fixed(core::Delay<svc::minute>{1});
constexpr svc::SleepMinutes kTwoMinutes =
    svc::SleepMinutes::fixed(core::Delay<svc::minute>{2});
constexpr svc::SleepMinutes kLongestSleep =
    svc::SleepMinutes::fixed(core::Delay<svc::minute>{120});

/// Length of two minutes and where their fade out starts.
constexpr core::Delay<core::ms> kTwoMinutesMs{120000};
constexpr core::Delay<core::ms> kFadeStartsAtMs{90000};

/// A start 50 s before 2^32 ms, the range of a 32-bit clock.
constexpr core::Instant<core::ms> kNearWrapMs{
    core::Delay<core::ms>{4294917295}};

/// The shortest step of the clock.
constexpr core::Delay<core::ms> kOneMs{1};

/// Half way through the fade out, and the last millisecond of the sleep.
constexpr core::Delay<core::ms> kHalfFadeAtMs{105000};
constexpr core::Delay<core::ms> kLastSleepMs{119999};

/// Time left half way through the fade out, and at the end.
constexpr core::Delay<core::ms> kLeftAtHalfFade{15000};
constexpr core::Delay<core::ms> kNothingLeft{0};

/// The first instant of the clock, before the start.
constexpr core::Instant<core::ms> kBeforeTheStart{core::Delay<core::ms>{0}};

/// Progress of the fade out at its start, middle, last instant and end.
constexpr svc::FadeProgress kNoProgress =
    svc::FadeProgress::fixed(core::Ratio<core::percent>{0});
constexpr svc::FadeProgress kHalfProgress =
    svc::FadeProgress::fixed(core::Ratio<core::percent>{50});
constexpr svc::FadeProgress kLastProgress =
    svc::FadeProgress::fixed(core::Ratio<core::percent>{99});
constexpr svc::FadeProgress kFullProgress =
    svc::FadeProgress::fixed(core::Ratio<core::percent>{100});

/// Chosen volumes and what they are faded to.
constexpr core::VolumeLevel kQuietChoice =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-300});
constexpr core::VolumeLevel kQuietAtHalf =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-550});
constexpr core::VolumeLevel kQuietAtLast =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-795});
constexpr core::VolumeLevel kSilent =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-800});
constexpr core::VolumeLevel kFlatChoice =
    core::VolumeLevel::fixed(core::Level<core::ddB>{0});
constexpr core::VolumeLevel kFlatAtHalf =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-400});
constexpr core::VolumeLevel kLoudestChoice =
    core::VolumeLevel::fixed(core::Level<core::ddB>{120});
constexpr core::VolumeLevel kLoudestAtHalf =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-340});

/// Status before anything, and one in the middle of a fade out.
constexpr svc::SleepStatus kIdleStatus{};
constexpr svc::SleepStatus kFadingStatus{
    svc::SleepPhase::Fading, core::Delay<core::s>{15}, 0};

/// Requests each of the two threads goes through.
constexpr std::size_t kManyRequests = 1000;

/// No time after the start, one tick of the services and one minute.
constexpr core::Delay<core::ms> kAtOnce{0};
constexpr core::Delay<core::ms> kTickMs{200};
constexpr core::Delay<core::ms> kOneMinuteMs{60000};

/// A volume chosen during the fade, and half way down from it.
constexpr core::VolumeLevel kFadeChoice =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-200});
constexpr core::VolumeLevel kFadeChoiceAtHalf =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-500});

/// A volume that is not the default and survives a restart unchanged.
constexpr core::VolumeLevel kSoftChoice =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-400});

/// The loudest the last step of a fade may be.
constexpr core::VolumeLevel kNearlySilent =
    core::VolumeLevel::fixed(core::Level<core::ddB>{-790});

/// Seconds left, rounded up.
constexpr core::Delay<core::s> kTwoMinutesLeft{120};
constexpr core::Delay<core::s> kSecondsAtHalfFade{15};

/// Commands that fail in a row, a few and more than a test needs.
constexpr std::size_t kThreeFailures = 3;
constexpr std::size_t kManyFailures = 1000;

}  // namespace svc_test
