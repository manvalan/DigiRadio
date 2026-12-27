// uses-cert: stamp-file GOLD 605C-262A-A0C1-7BAE
/// @file
/// Tests of the time until the next alarm that powers the radio on.
#include <gtest/gtest.h>

#include "alarm_test_constants.hpp"
#include "local_time_values.hpp"
#include "svc/next_alarm_view.hpp"

namespace {

using namespace alarm_test;
using svc_test::localAt;
using svc::Alarm;
using svc::AlarmAction;
using svc::AlarmSchedule;

/// Midnight of a Monday, when the tests ask.
const svc::LocalTime kMondayMidnight =
    localAt(svc::Weekday::Monday, 0, 0);

/// An alarm of every day at that hour that does that action.
// uses-cert: stamp GOLD 760E-61E6-4625-6821
Alarm alarmAt(int hour, AlarmAction action)
{
    svc::AlarmSpec spec;
    spec.action = action;
    spec.time = *svc::AlarmTime::make(hour, 0, kEveryDay);
    if (action == AlarmAction::TurnOn) {
        spec.station = svc::TuneTarget{kFmKhz};
    }
    return *Alarm::create(spec);
}

/// The seconds from Monday midnight to that hour.
// uses-cert: stamp GOLD F7B8-9843-495B-D4B7
core::Delay<core::s> hoursFromMidnight(int hour)
{
    return *alarmAt(hour, AlarmAction::TurnOff).timeUntil(kMondayMidnight);
}

}  // namespace

// uses-cert: stamp GOLD 949E-6740-BCEB-5E9F
TEST(NextPowerOnIn, IsNoneWithoutAlarms)
{
    EXPECT_FALSE(svc::nextPowerOnIn(AlarmSchedule{}, kMondayMidnight));
}

// uses-cert: stamp GOLD 3910-7DEB-1C80-C5D9
TEST(NextPowerOnIn, IsTheSoonestAlarmThatTurnsTheRadioOn)
{
    AlarmSchedule schedule;
    ASSERT_TRUE(schedule.add(alarmAt(kHour, AlarmAction::TurnOn)));
    ASSERT_TRUE(schedule.add(alarmAt(2, AlarmAction::TurnOn)));

    EXPECT_EQ(svc::nextPowerOnIn(schedule, kMondayMidnight),
              hoursFromMidnight(2));
}

// uses-cert: stamp GOLD ACE6-DFB1-942C-532F
TEST(NextPowerOnIn, TheSoonestWinsWhateverItsPlaceInTheTable)
{
    AlarmSchedule schedule;
    ASSERT_TRUE(schedule.add(alarmAt(2, AlarmAction::TurnOn)));
    ASSERT_TRUE(schedule.add(alarmAt(kHour, AlarmAction::TurnOn)));

    EXPECT_EQ(svc::nextPowerOnIn(schedule, kMondayMidnight),
              hoursFromMidnight(2));
}

// uses-cert: stamp GOLD FBE6-50BA-E515-3117
TEST(NextPowerOnIn, AnAlarmThatTurnsTheRadioOffNeverWakesIt)
{
    AlarmSchedule schedule;
    ASSERT_TRUE(schedule.add(alarmAt(1, AlarmAction::TurnOff)));
    ASSERT_TRUE(schedule.add(alarmAt(kHour, AlarmAction::TurnOn)));

    EXPECT_EQ(svc::nextPowerOnIn(schedule, kMondayMidnight),
              hoursFromMidnight(kHour));
}

// uses-cert: stamp GOLD 2150-B98B-61C6-99F8
TEST(NextPowerOnIn, ADisabledAlarmNeverWakesIt)
{
    svc::AlarmSpec spec = alarmAt(1, AlarmAction::TurnOn).spec();
    spec.state = svc::AlarmState::Disabled;
    AlarmSchedule schedule;
    ASSERT_TRUE(schedule.add(*Alarm::create(spec)));

    EXPECT_FALSE(svc::nextPowerOnIn(schedule, kMondayMidnight));
}

// uses-cert: stamp GOLD 6F14-2CC1-098E-1DD3
TEST(NoAlarmsView, NeverHasANextAlarm)
{
    const svc::NoAlarmsView view;
    const core::Instant<core::ms> start{core::Delay<core::ms>{0}};
    EXPECT_FALSE(view.nextIn(start));
}
