// uses-cert: stamp-file GOLD F79D-CD39-AB07-5215
/// @file
/// Values of the local clock: the fields of a local time and the time of
/// Rome.
#pragma once

#include <chrono>

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace svc {

/// Seconds in a minute.
inline constexpr int kSecondsPerMinute = 60;

/// Latest hour of a day and latest minute of an hour; the earliest are 0.
inline constexpr int kLastHourOfDay = 23;
inline constexpr int kLastMinuteOfHour = 59;

/// Offset of Rome from UTC: winter and summer time.
inline constexpr core::Delay<core::s> kRomeWinterOffset{3600};
inline constexpr core::Delay<core::s> kRomeSummerOffset{7200};

/// EU rule: summer time runs from the last Sunday of March to the last
/// Sunday of October, changing this long after midnight UTC.
inline constexpr core::Delay<core::s> kDstChangeUtc{3600};
inline constexpr std::chrono::month kDstStartMonth = std::chrono::March;
inline constexpr std::chrono::month kDstEndMonth = std::chrono::October;

}  // namespace svc
