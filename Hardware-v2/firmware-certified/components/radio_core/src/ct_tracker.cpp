// uses-cert: stamp-file GOLD 9DDD-95FC-D600-263E
/// @file
/// Clock time.

#include "radio/ct_tracker.hpp"

#include <chrono>

#include "radio/rds_constants.hpp"

namespace radio {

namespace {

/// Whether blocks B, C and D of a 4A group can be used.
// uses-cert: stamp GOLD 2757-F64F-C3DF-4A47
bool carriesTime(const RdsGroup& group) noexcept
{
    return group.code() == kRdsClockGroup &&
           group.quality(RdsBlockId::B) != BlockQuality::Rejected &&
           group.quality(RdsBlockId::C) != BlockQuality::Rejected &&
           group.quality(RdsBlockId::D) != BlockQuality::Rejected;
}

/// Modified Julian Day of the group.
// uses-cert: stamp GOLD 8FC8-C30E-4168-3DBD
std::int64_t dayOf(const RdsGroup& group) noexcept
{
    const std::uint32_t high =
        group.word(RdsBlockId::B).value & kCtMjdHighMask;
    return (high << kCtMjdHighShift) |
           (group.word(RdsBlockId::C).value >> 1U);
}

/// Seconds from midnight; empty for an impossible hour or minute.
// uses-cert: stamp GOLD 792A-C1D7-5127-CD25
std::optional<std::int64_t> secondsOfDay(const RdsGroup& group) noexcept
{
    const unsigned c = group.word(RdsBlockId::C).value;
    const unsigned d = group.word(RdsBlockId::D).value;
    const unsigned hour =
        ((c & 1U) << kCtHourHighShift) | (d >> kCtHourLowShift);
    const unsigned minute = (d >> kCtMinuteShift) & kCtMinuteMask;
    if (hour >= kCtHours || minute >= kCtMinutes) {
        return std::nullopt;
    }
    return hour * kSecondsPerHour + minute * kSecondsPerMinute;
}

/// Whether the station clock moved as the board clock did.
// uses-cert: stamp GOLD B7B1-2970-3497-FC55
bool agree(const FmTimeReading& before, const FmTimeReading& now) noexcept
{
    const core::Delay<core::s> station = now.utc - before.utc;
    const core::Delay<core::ms> drift =
        core::Delay<core::ms>{station.value() * kMsPerSecond} -
        (now.readAt - before.readAt);
    return station > core::Delay<core::s>{0} &&
           std::chrono::abs(std::chrono::milliseconds{drift.value()}) <=
               std::chrono::milliseconds{kCtCoherence.value()};
}

}  // namespace

// uses-cert: stamp GOLD BE30-1021-C18F-122D
std::optional<UtcTime> decodeClockTime(const RdsGroup& group) noexcept
{
    if (!carriesTime(group)) {
        return std::nullopt;
    }
    const std::int64_t day = dayOf(group);
    const auto seconds = secondsOfDay(group);
    if (day < kCtMjdUnixOrigin || day > kCtMjdLast || !seconds) {
        return std::nullopt;
    }
    return UtcTime{core::Delay<core::s>{
        (day - kCtMjdUnixOrigin) * kSecondsPerDay + *seconds}};
}

// uses-cert: stamp GOLD DE16-406E-70D2-2C1C
void CtTracker::apply(const RdsGroup& group,
                      core::Instant<core::ms> at) noexcept
{
    const auto utc = decodeClockTime(group);
    if (!utc) {
        return;
    }
    const FmTimeReading reading{*utc, at};
    if (last_ && agree(*last_, reading)) {
        trusted_ = reading;
    }
    last_ = reading;
}

// uses-cert: stamp GOLD 18F0-9451-2482-671F
std::optional<FmTimeReading> CtTracker::latest() const noexcept
{
    return last_;
}

// uses-cert: stamp GOLD 7D57-0A4D-DD28-E432
std::optional<FmTimeReading> CtTracker::trusted() const noexcept
{
    return trusted_;
}

// uses-cert: stamp GOLD E734-7466-F683-418C
void CtTracker::reset() noexcept
{
    last_.reset();
    trusted_.reset();
}

}  // namespace radio
