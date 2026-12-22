// uses-cert: stamp-file GOLD 6224-9AB8-36DD-CD01
/// @file
/// Values of the local clock: the fields of a local time and the time of
/// Rome.
#pragma once

#include <chrono>

#include "core/quantity.hpp"
#include "core/point.hpp"
#include "core/units.hpp"
#include "svc/utc_time.hpp"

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

/// A sample outside these instants is wrong: 2026-01-01 00:00:00 and
/// 2099-12-31 23:59:59 UTC.
inline constexpr UtcTime kMinPlausibleUtc{core::Delay<core::s>{1767225600}};
inline constexpr UtcTime kMaxPlausibleUtc{core::Delay<core::s>{4102444799}};

/// A source silent for this long no longer holds back a worse one.
inline constexpr core::Delay<core::s> kSourceExpiry{21600};

}  // namespace svc
