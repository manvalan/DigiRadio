// uses-cert: stamp-file GOLD 27F2-4225-97A3-5473
/// @file
/// Clock time.

#include "radio/ct_tracker.hpp"

#include <chrono>

#include "radio/rds_constants.hpp"

namespace radio {

namespace {

/// Whether blocks B, C and D of a 4A group can be used.
// uses-cert: stamp GOLD 3927-4393-CC82-10AC
bool carriesTime(const RdsGroup& group) noexcept
{
    return group.code() == kRdsClockGroup &&
           group.quality(RdsBlockId::B) != BlockQuality::Rejected &&
           group.quality(RdsBlockId::C) != BlockQuality::Rejected &&
           group.quality(RdsBlockId::D) != BlockQuality::Rejected;
}

/// Modified Julian Day of the group.
// uses-cert: stamp GOLD 1653-6FF1-1CA2-CDC7
std::int64_t dayOf(const RdsGroup& group) noexcept
{
    const std::uint32_t high =
        group.word(RdsBlockId::B).value & kCtMjdHighMask;
    return (high << kCtMjdHighShift) |
           (group.word(RdsBlockId::C).value >> 1U);
}

/// Seconds from midnight; empty for an impossible hour or minute.
// uses-cert: stamp GOLD 3D89-AB81-3A02-ADBA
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
// uses-cert: stamp GOLD 7F89-6F08-F931-AF9A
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

// uses-cert: stamp GOLD CD24-C26F-2652-C1F7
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

// uses-cert: stamp GOLD 0375-D498-B8B2-E2A6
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

// uses-cert: stamp GOLD CBE7-1D62-67F3-DF04
std::optional<FmTimeReading> CtTracker::latest() const noexcept
{
    return last_;
}

// uses-cert: stamp GOLD B5BF-F721-2738-F1DC
std::optional<FmTimeReading> CtTracker::trusted() const noexcept
{
    return trusted_;
}

// uses-cert: stamp GOLD B81E-B6AD-3484-1599
void CtTracker::reset() noexcept
{
    last_.reset();
    trusted_.reset();
}

}  // namespace radio
