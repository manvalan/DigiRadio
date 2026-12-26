// uses-cert: stamp-file GOLD 1E0F-E7DF-98C4-CA4B
/// @file
/// Tests of the journal of the alarms.
#include <gtest/gtest.h>

#include <cstdint>

#include "alarm_journal_test_constants.hpp"
#include "svc/alarm_journal.hpp"

namespace {

using namespace alarm_test;
using svc::AlarmJournal;
using svc::AlarmOutcome;
using svc::JournalSeen;

/// The identity with this number.
// uses-cert: stamp GOLD 6802-490D-8AC0-EF43
svc::AlarmId idOf(std::uint32_t number)
{
    return *svc::AlarmId::make(number);
}

/// The minute this many after Monday 07:00.
// uses-cert: stamp GOLD 7688-2111-AC9C-52C4
svc::LocalMinute minuteAfter(std::int64_t count)
{
    return svc::LocalMinute{core::Delay<svc::minute>{kMondaySeven + count}};
}

/// A journal with the alarms 1 to 8, alarm n at minute n.
// uses-cert: stamp GOLD B023-3633-1EBD-A2EA
AlarmJournal fullJournal()
{
    AlarmJournal journal;
    for (std::uint32_t number = 1; number < kNinthAlarm; ++number) {
        journal.record(
            {idOf(number), minuteAfter(number), AlarmOutcome::Completed});
    }
    return journal;
}

/// How many places hold an entry.
// uses-cert: stamp GOLD ED1E-5701-4A2C-674D
std::size_t held(const AlarmJournal& journal)
{
    std::size_t count = 0;
    for (const auto& entry : journal.entries()) {
        count += entry ? 1 : 0;
    }
    return count;
}

// uses-cert: stamp GOLD ADE8-764C-F5DD-F2F9
TEST(AlarmJournal, HasSeenNothingWhenNew)
{
    const AlarmJournal journal;
    EXPECT_EQ(journal.seen(idOf(1), minuteAfter(0)), JournalSeen::No);
    EXPECT_FALSE(journal.latest());
}

// uses-cert: stamp GOLD 4A77-8841-A517-4CDC
TEST(AlarmJournal, SeesTheRecordedAlarmAtItsMinuteOnly)
{
    AlarmJournal journal;
    journal.record({idOf(1), minuteAfter(0), AlarmOutcome::Triggered});
    EXPECT_EQ(journal.seen(idOf(1), minuteAfter(0)), JournalSeen::Yes);
    EXPECT_EQ(journal.seen(idOf(1), minuteAfter(1)), JournalSeen::No);
    EXPECT_EQ(journal.seen(idOf(2), minuteAfter(0)), JournalSeen::No);
}

// uses-cert: stamp GOLD 37C7-0B44-41B1-9DD1
TEST(AlarmJournal, ReplacesTheEntryOfTheSameAlarm)
{
    AlarmJournal journal;
    journal.record({idOf(1), minuteAfter(0), AlarmOutcome::Triggered});
    journal.record({idOf(1), minuteAfter(1), AlarmOutcome::Started});
    EXPECT_EQ(held(journal), 1U);
    ASSERT_TRUE(journal.latest());
    EXPECT_EQ(journal.latest()->outcome, AlarmOutcome::Started);
    EXPECT_EQ(journal.seen(idOf(1), minuteAfter(0)), JournalSeen::No);
}

// uses-cert: stamp GOLD F705-A446-5918-AB31
TEST(AlarmJournal, NamesTheLatestMinute)
{
    AlarmJournal journal;
    journal.record({idOf(1), minuteAfter(2), AlarmOutcome::Completed});
    journal.record({idOf(2), minuteAfter(1), AlarmOutcome::Completed});
    ASSERT_TRUE(journal.latest());
    EXPECT_EQ(journal.latest()->id, idOf(1));
}

// uses-cert: stamp GOLD 3223-1EDC-6AE2-8C1F
TEST(AlarmJournal, DropsTheOldestEntryForANinthAlarm)
{
    AlarmJournal journal = fullJournal();
    journal.record(
        {idOf(kNinthAlarm), minuteAfter(0), AlarmOutcome::Triggered});
    EXPECT_EQ(journal.seen(idOf(1), minuteAfter(1)), JournalSeen::No);
    EXPECT_EQ(journal.seen(idOf(2), minuteAfter(2)), JournalSeen::Yes);
    EXPECT_EQ(journal.seen(idOf(kNinthAlarm), minuteAfter(0)),
              JournalSeen::Yes);
}

}  // namespace
