// uses-cert: stamp-file GOLD 7624-EAEC-B5EB-8121
/// @file
/// Tests of what fires as the local time goes by.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "alarm_journal_test_constants.hpp"
#include "alarm_test_constants.hpp"
#include "alarm_trigger_test_constants.hpp"
#include "svc/alarm_trigger.hpp"

namespace {

using namespace alarm_test;
using svc::AlarmSchedule;

/// The minute with this number.
// uses-cert: stamp GOLD 35FB-3DB9-B7AA-9900
svc::LocalMinute minuteOf(std::int64_t number)
{
    return svc::LocalMinute{core::Delay<svc::minute>{number}};
}

/// An alarm that turns the radio off at that time.
// uses-cert: stamp GOLD ED69-54FE-F7AE-3B5B
svc::AlarmSpec specAt(int hour, int minute, int days = kEveryDay)
{
    svc::AlarmSpec spec;
    spec.action = svc::AlarmAction::TurnOff;
    spec.time = *svc::AlarmTime::make(hour, minute, days);
    return spec;
}

/// A trigger with its table and journal, run as its caller runs it.
// uses-cert: stamp GOLD 4E51-06E9-653B-5060
struct Watch {
    AlarmSchedule schedule{};
    svc::AlarmJournal journal{};
    svc::AlarmTrigger trigger{};

    /// Adds the alarm of the spec.
    // uses-cert: stamp GOLD 7715-86B3-0F5A-BFCD
    void add(const svc::AlarmSpec& spec)
    {
        EXPECT_TRUE(schedule.add(*svc::Alarm::create(spec)));
    }

    /// Takes what is due at the minute and records it.
    // uses-cert: stamp GOLD 663F-B2FA-93AA-DC5A
    std::vector<std::int64_t> takeAt(std::int64_t number)
    {
        std::vector<std::int64_t> fired;
        const auto stamp = svc::localStampOf(minuteOf(number));
        trigger.advance(stamp);
        for (const auto& due : trigger.due(schedule, journal)) {
            journal.record(
                {due.entry.id, due.minute, svc::AlarmOutcome::Triggered});
            fired.push_back(due.minute.fromOrigin().value());
        }
        return fired;
    }
};

/// A watch with one alarm every Sunday at 02:30.
// uses-cert: stamp GOLD 22CF-BAE9-BC57-4BC6
Watch sundayHalfPastTwo()
{
    Watch watch;
    watch.add(specAt(kTwo, kThirty, kSundayOnly));
    return watch;
}

using Fired = std::vector<std::int64_t>;

// uses-cert: stamp GOLD C54A-EEC9-D38A-EF0F
TEST(AlarmTrigger, HasNothingDueBeforeTheFirstAdvanceAndAfterForgetting)
{
    Watch watch;
    watch.add(specAt(kSeven, 0));
    EXPECT_TRUE(watch.trigger.due(watch.schedule, watch.journal).empty());
    watch.trigger.advance(svc::localStampOf(minuteOf(kMondaySeven)));
    EXPECT_EQ(watch.trigger.due(watch.schedule, watch.journal).size(), 1U);
    watch.trigger.forget();
    EXPECT_TRUE(watch.trigger.due(watch.schedule, watch.journal).empty());
}

// uses-cert: stamp GOLD DBA9-7E5C-32E6-217A
TEST(AlarmTrigger, FiresOnceInTheJumpOfMarch)
{
    Watch watch = sundayHalfPastTwo();
    EXPECT_EQ(watch.takeAt(kMarchBefore), Fired{});
    EXPECT_EQ(watch.takeAt(kMarchAfter), Fired{kMarchHalf});
    EXPECT_EQ(watch.takeAt(kMarchAfter), Fired{});
}

// uses-cert: stamp GOLD BE40-3678-E700-60DF
TEST(AlarmTrigger, DoesNotRecoverWhatWentByBeforeTheFirstCall)
{
    Watch watch = sundayHalfPastTwo();
    EXPECT_EQ(watch.takeAt(kMarchAfter), Fired{});
}

// uses-cert: stamp GOLD 690B-7B60-8571-0DCB
TEST(AlarmTrigger, FiresOnceInTheTwoHoursOfOctober)
{
    Watch watch = sundayHalfPastTwo();
    EXPECT_EQ(watch.takeAt(kOctoberHalf), Fired{kOctoberHalf});
    for (const std::int64_t again :
         {kOctoberLast, kOctoberTwo, kOctoberHalf}) {
        EXPECT_EQ(watch.takeAt(again), Fired{}) << again;
    }
}

// uses-cert: stamp GOLD D426-B6F2-06E5-EBF5
TEST(AlarmTrigger, DoesNotFireAgainAfterARestartWithTheSameJournal)
{
    Watch watch = sundayHalfPastTwo();
    EXPECT_EQ(watch.takeAt(kOctoberHalf), Fired{kOctoberHalf});
    watch.trigger = svc::AlarmTrigger{};
    EXPECT_EQ(watch.takeAt(kOctoberHalf), Fired{});
}

// uses-cert: stamp GOLD AD1D-BBE4-CEA0-D397
TEST(AlarmTrigger, FiresOnceInItsMinuteOnItsDays)
{
    Watch watch;
    watch.add(specAt(kSeven, 0, kWorkDays));
    EXPECT_EQ(watch.takeAt(kMondaySeven), Fired{kMondaySeven});
    EXPECT_EQ(watch.takeAt(kMondaySeven), Fired{});
    watch.trigger.forget();
    const std::int64_t saturday = kMondaySeven + kFive * kMinutesOfDay;
    EXPECT_EQ(watch.takeAt(saturday), Fired{});
}

// uses-cert: stamp GOLD B860-0D86-7DB3-1046
TEST(AlarmTrigger, NeverFiresADisabledAlarm)
{
    Watch watch;
    svc::AlarmSpec spec = specAt(kSeven, 0);
    spec.state = svc::AlarmState::Disabled;
    watch.add(spec);
    EXPECT_EQ(watch.takeAt(kMondaySeven), Fired{});
}

/// What fires when the time jumps from before 07:00 to after it.
// uses-cert: stamp GOLD DB7C-BF2A-9C06-BF05
Fired acrossSeven(std::int64_t jump)
{
    Watch watch;
    watch.add(specAt(kSeven, 0));
    EXPECT_EQ(watch.takeAt(kMondaySeven - 1), Fired{});
    return watch.takeAt(kMondaySeven - 1 + jump);
}

// uses-cert: stamp GOLD CE51-4114-0636-898A
TEST(AlarmTrigger, CatchesUpAJumpOfAtMostSixtyOneMinutes)
{
    EXPECT_EQ(acrossSeven(kLongestGap), Fired{kMondaySeven});
    EXPECT_EQ(acrossSeven(kLongestGap + 1), Fired{});
}

// uses-cert: stamp GOLD 74CB-FBBB-C18E-3042
TEST(AlarmTrigger, LooksOnlyAtTheCurrentMinuteAfterForgetting)
{
    Watch watch;
    watch.add(specAt(kSeven, 0));
    EXPECT_EQ(watch.takeAt(kMondaySeven - 1), Fired{});
    watch.trigger.forget();
    EXPECT_EQ(watch.takeAt(kMondaySeven + 1), Fired{});
}

// uses-cert: stamp GOLD 560E-768A-DCE1-5AA3
TEST(AlarmTrigger, FiresAtMidnightOfTheNextDay)
{
    Watch watch;
    watch.add(specAt(0, 0));
    const std::int64_t midnight =
        kMondaySeven - kMondaySeven % kMinutesOfDay + kMinutesOfDay;
    EXPECT_EQ(watch.takeAt(midnight - 1), Fired{});
    EXPECT_EQ(watch.takeAt(midnight), Fired{midnight});
}

// uses-cert: stamp GOLD 72BE-EF46-2F84-7FB5
TEST(AlarmTrigger, FiresAgainWhenMovedToALaterTime)
{
    Watch watch;
    watch.add(specAt(kSeven, 0));
    EXPECT_EQ(watch.takeAt(kMondaySeven), Fired{kMondaySeven});
    EXPECT_TRUE(watch.schedule.replace(
        svc::AlarmId::fixed(1), *svc::Alarm::create(specAt(kSeven, kFive))));
    EXPECT_EQ(watch.takeAt(kMondaySeven + kFive),
              Fired{kMondaySeven + kFive});
}

// uses-cert: stamp GOLD AEED-EF1C-C9B8-5735
TEST(AlarmTrigger, FiresAnAlarmAddedForTheCurrentMinute)
{
    Watch watch;
    EXPECT_EQ(watch.takeAt(kMondaySeven), Fired{});
    // The person adds, during 07:00, an alarm for 07:00: the next tick
    // of the same minute must still fire it.
    watch.add(specAt(kSeven, 0));
    EXPECT_EQ(watch.takeAt(kMondaySeven), Fired{kMondaySeven});
}

// uses-cert: stamp GOLD FABB-59B8-6AA1-6D7F
TEST(AlarmTrigger, TellsAllTheAlarmsOfAJumpWithTheirMinutes)
{
    Watch watch;
    watch.add(specAt(kTwo, kTen));
    watch.add(specAt(kTwo, kForty));
    EXPECT_EQ(watch.takeAt(kMarchBefore), Fired{});
    EXPECT_EQ(watch.takeAt(kMarchAfter), (Fired{kMarchTen, kMarchForty}));
}

}  // namespace
