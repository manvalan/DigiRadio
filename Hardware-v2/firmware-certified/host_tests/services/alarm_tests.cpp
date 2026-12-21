// uses-cert: stamp-file GOLD ED90-F045-9727-DCF3
/// @file
/// Tests of one alarm and of its limits.
#include <gtest/gtest.h>

#include <cstdint>
#include <optional>

#include "alarm_test_constants.hpp"
#include "svc/alarm.hpp"

namespace {

using namespace alarm_test;
using svc::Alarm;
using svc::AlarmError;
using svc::AlarmSpec;

/// The error of the spec, or nothing when it is accepted.
// uses-cert: stamp GOLD 008D-189C-AEE9-FAE9
std::optional<AlarmError> refusal(const AlarmSpec& spec)
{
    const auto alarm = Alarm::create(spec);
    return alarm ? std::nullopt : std::optional(alarm.error());
}

/// A spec with that time and every other value accepted.
// uses-cert: stamp GOLD 63C8-E7B9-E0B2-DFEE
AlarmSpec at(int hour, int minute, int days)
{
    AlarmSpec spec;
    spec.action = svc::AlarmAction::TurnOff;
    spec.time = {hour, minute, days};
    return spec;
}

// uses-cert: stamp GOLD CAEB-0289-E8A5-FFBA
TEST(Alarm, AcceptsTheEdgesOfTheTime)
{
    EXPECT_FALSE(refusal(at(0, 0, kMondayOnly)));
    EXPECT_FALSE(refusal(at(kLastHour, kLastMinute, kEveryDay)));
}

// uses-cert: stamp GOLD 302A-476D-99DE-8600
TEST(Alarm, RefusesAnHourOutOfRange)
{
    EXPECT_EQ(refusal(at(kBelowZero, 0, kEveryDay)), AlarmError::BadHour);
    EXPECT_EQ(refusal(at(kHourAboveRange, 0, kEveryDay)),
              AlarmError::BadHour);
}

// uses-cert: stamp GOLD 984D-3CBD-3584-66EF
TEST(Alarm, RefusesAMinuteOutOfRange)
{
    EXPECT_EQ(refusal(at(0, kBelowZero, kEveryDay)), AlarmError::BadMinute);
    EXPECT_EQ(refusal(at(0, kMinuteAboveRange, kEveryDay)),
              AlarmError::BadMinute);
}

// uses-cert: stamp GOLD 79ED-C2EF-46DF-8468
TEST(Alarm, RefusesNoDayAndUnknownDays)
{
    EXPECT_EQ(refusal(at(0, 0, kNoDay)), AlarmError::BadDays);
    EXPECT_EQ(refusal(at(0, 0, kDaysAboveRange)), AlarmError::BadDays);
    EXPECT_EQ(refusal(at(0, 0, kBelowZero)), AlarmError::BadDays);
}

}  // namespace
