// uses-cert: stamp-file GOLD AFAF-FEDE-CBB5-44AD
/// @file
/// Values of the tests of the alarm runner.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"
#include "core/units.hpp"
#include "svc/minute_unit.hpp"

namespace alarm_test {

/// The hour of the alarms of the tests, and their minutes.
inline constexpr int kAlarmHour = 7;
inline constexpr int kFirstMinute = 0;
inline constexpr int kSecondMinute = 1;

/// Every day of the week.
inline constexpr int kEveryDay = 0x7F;

/// Durations: a station that stays on, and one minute.
inline constexpr core::Delay<svc::minute> kStaysOn{0};
inline constexpr core::Delay<svc::minute> kRingsOneMinute{1};

/// Fade of the alarms of the tests.
inline constexpr core::Delay<core::s> kRunnerFade{30};

/// Steps of the local clock from the first alarm.
inline constexpr core::Delay<svc::minute> kOneMinuteOn{1};
inline constexpr core::Delay<svc::minute> kTwoMinutesOn{2};

/// Times the sound of the tests has been on.
inline constexpr core::Delay<core::ms> kPastTheFade{31000};
inline constexpr core::Delay<core::ms> kPastTheMinute{61000};
inline constexpr core::Delay<core::ms> kPastTheBeep{601000};

/// Identities the table gives, in the order of the additions.
inline constexpr std::uint32_t kFirstId = 1;
inline constexpr std::uint32_t kSecondId = 2;

/// Calls of the other task in the thread test.
inline constexpr int kThreadCalls = 2000;

}  // namespace alarm_test
