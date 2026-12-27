// uses-cert: stamp-file GOLD 336D-B7DE-9FAA-2E2F
/// @file
/// The waits of the reconnection, at their edges.

#include <gtest/gtest.h>

#include "stream/reconnect_schedule.hpp"
#include "stream_test_constants.hpp"

namespace {

using stream::ReconnectSchedule;
using stream::RetryVerdict;
using stream::StreamError;
using namespace stream_test;

/// The retry falls due exactly this long after the instant of the failure.
// uses-cert: stamp GOLD DECF-B24B-9C16-41E0
void expectDueAfter(const ReconnectSchedule& schedule,
                    core::Instant<core::ms> failed,
                    core::Delay<core::ms> wait)
{
    EXPECT_EQ(schedule.verdict(failed + wait - kOneMs), RetryVerdict::Wait);
    EXPECT_EQ(schedule.verdict(failed + wait), RetryVerdict::Retry);
    EXPECT_EQ(schedule.verdict(failed + wait + kOneMs), RetryVerdict::Retry);
}

// uses-cert: stamp GOLD 71A7-7DB8-48A7-C0D1
TEST(ReconnectSchedule, IsFirmOnlyForALoopAndNoMemory)
{
    EXPECT_TRUE(stream::isFirm(StreamError::PlaylistLoop));
    EXPECT_TRUE(stream::isFirm(StreamError::OutOfMemory));
    EXPECT_FALSE(stream::isFirm(StreamError::ConnectFailed));
    EXPECT_FALSE(stream::isFirm(StreamError::UnsupportedFormat));
    EXPECT_FALSE(stream::isFirm(StreamError::DecoderFailed));
}

// uses-cert: stamp GOLD 9015-2ED9-6D74-659C
TEST(ReconnectSchedule, AsksForNothingBeforeAFailure)
{
    EXPECT_EQ(ReconnectSchedule().verdict(kOpened + kLongAfter),
              RetryVerdict::Wait);
}

// uses-cert: stamp GOLD 50F5-7B3D-107D-0A43
TEST(ReconnectSchedule, WaitsOneTwoFiveThenTenSeconds)
{
    ReconnectSchedule schedule;
    core::Instant<core::ms> now = kOpened;
    for (const auto wait : kBackoffSteps) {
        schedule.fail(StreamError::ConnectFailed, now);
        expectDueAfter(schedule, now, wait);
        now = now + wait;
        schedule.attempted();
    }
}

// uses-cert: stamp GOLD F192-91B1-4741-D311
TEST(ReconnectSchedule, AStartedAttemptIsNotDueAgain)
{
    ReconnectSchedule schedule;
    schedule.fail(StreamError::HttpStatus, kOpened);
    schedule.attempted();
    EXPECT_EQ(schedule.verdict(kOpened + kLongAfter), RetryVerdict::Wait);
}

// uses-cert: stamp GOLD D712-E468-8664-B8C3
TEST(ReconnectSchedule, PausesThirtySecondsForAFormatItCannotPlay)
{
    ReconnectSchedule schedule;
    schedule.fail(StreamError::UnsupportedFormat, kOpened);
    expectDueAfter(schedule, kOpened, kFormatPause);
    schedule.fail(StreamError::ConnectFailed, kOpened);
    expectDueAfter(schedule, kOpened, kFirstWait);
}

/// Fails, sounds for so long, fails again: the second failure is returned
/// to the caller through the schedule.
// uses-cert: stamp GOLD 3B34-25D8-6F6E-6735
ReconnectSchedule failedAfterSound(core::Delay<core::ms> sound)
{
    ReconnectSchedule schedule;
    schedule.fail(StreamError::ConnectFailed, kOpened);
    schedule.sounding(kOpened);
    schedule.sounding(kOpened + sound);
    schedule.fail(StreamError::ConnectFailed, kOpened + sound);
    return schedule;
}

// uses-cert: stamp GOLD 550E-0EA5-34E7-E632
TEST(ReconnectSchedule, StartsOverAfterAMinuteOfSound)
{
    expectDueAfter(failedAfterSound(kSteadyTime - kOneMs),
                   kOpened + kSteadyTime - kOneMs, kSecondWait);
    expectDueAfter(failedAfterSound(kSteadyTime), kOpened + kSteadyTime,
                   kFirstWait);
    expectDueAfter(failedAfterSound(kSteadyTime + kOneMs),
                   kOpened + kSteadyTime + kOneMs, kFirstWait);
}

// uses-cert: stamp GOLD 93ED-1760-3951-B3D9
TEST(ReconnectSchedule, SoundBrokenByASilenceDoesNotAddUp)
{
    ReconnectSchedule schedule;
    schedule.fail(StreamError::ConnectFailed, kOpened);
    schedule.sounding(kOpened);
    schedule.silent(kOpened + kSteadyTime - kOneMs);
    schedule.sounding(kOpened + kSteadyTime);
    const auto failed = kOpened + kSteadyTime + kSteadyTime - kOneMs;
    schedule.fail(StreamError::ConnectFailed, failed);
    expectDueAfter(schedule, failed, kSecondWait);
}

// uses-cert: stamp GOLD 1052-B03A-DA83-DB72
TEST(ReconnectSchedule, AMinuteOfSoundCountsWhenItEndsInSilence)
{
    ReconnectSchedule schedule;
    schedule.fail(StreamError::ConnectFailed, kOpened);
    schedule.sounding(kOpened);
    schedule.silent(kOpened + kSteadyTime);
    schedule.fail(StreamError::ConnectFailed, kOpened + kLongAfter);
    expectDueAfter(schedule, kOpened + kLongAfter, kFirstWait);
}

// uses-cert: stamp GOLD CA26-65E5-15F9-01B8
TEST(ReconnectSchedule, NeverRetriesAfterAFirmErrorUntilACommand)
{
    ReconnectSchedule schedule;
    schedule.fail(StreamError::PlaylistLoop, kOpened);
    schedule.fail(StreamError::ConnectFailed, kOpened);
    EXPECT_EQ(schedule.verdict(kOpened + kLongAfter), RetryVerdict::Wait);
    schedule.forget();
    schedule.fail(StreamError::ConnectFailed, kOpened);
    expectDueAfter(schedule, kOpened, kFirstWait);
}

// uses-cert: stamp GOLD B7CE-C673-C37F-451B
TEST(ReconnectSchedule, ACommandStartsTheBackoffOver)
{
    ReconnectSchedule schedule;
    schedule.fail(StreamError::ConnectFailed, kOpened);
    schedule.forget();
    EXPECT_EQ(schedule.verdict(kOpened + kLongAfter), RetryVerdict::Wait);
    schedule.fail(StreamError::ConnectFailed, kOpened);
    expectDueAfter(schedule, kOpened, kFirstWait);
}

}  // namespace
