// uses-cert: stamp-file GOLD A923-8126-5438-5D5E
/// @file
/// Values used by the tests of the sleep timer.
#pragma once

#include "core/point.hpp"
#include "core/units.hpp"
#include "svc/sleep_timer.hpp"

namespace svc_test {

/// Time of the start.
constexpr core::Instant<core::ms> kStartMs{core::Delay<core::ms>{1000}};

/// No sleep at all, and one minute more than the longest.
constexpr core::Delay<svc::minute> kNoMinutes{0};
constexpr core::Delay<svc::minute> kTooManyMinutes{121};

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

/// The attenuation half way through the fade out and at its end.
constexpr core::Level<core::dB> kNoAttenuation{0};
constexpr core::Level<core::dB> kHalfFadeDb{-22};
constexpr core::Level<core::dB> kLastFadeDb{-44};

}  // namespace svc_test
