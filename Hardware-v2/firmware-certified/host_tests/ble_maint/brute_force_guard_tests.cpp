// uses-cert: stamp-file GOLD 94C9-71E6-BCAE-59C0
/// @file
/// Host tests of the brute-force guard: the wait grows after each failure.

#include <algorithm>
#include <cstdint>
#include <thread>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/brute_force_guard.hpp"
#include "brute_force_test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// A duration of the tests.
using Delay = core::Delay<core::ms>;

using ble_maint::BruteForceGuard;
using ble_maint::kBleBaseWait;
using ble_maint::kBleFailuresBeforeWait;
using ble_maint::kBleMaxWait;
using ble_maint_test::kCounterWrap;
using ble_maint_test::kElapsedInsideWait;
using ble_maint_test::kFailuresBeyondCap;
using ble_maint_test::kFirstFailure;
using ble_maint_test::kLongAbsence;
using ble_maint_test::kSignedRange;
using ble_maint_test::kThirtyDays;

/// The moment every run of failures starts from.
constexpr Delay kStart{0};

/// Records the given number of failed sessions, all at the same moment.
// uses-cert: stamp GOLD 4DD7-8184-AAC3-042D
void recordFailures(BruteForceGuard& guard, std::uint32_t count,
                    Delay now)
{
    for (std::uint32_t index = 0; index < count; ++index) {
        guard.recordFailure(at(now));
    }
}

/// Wait the guard must report after the given number of failures: none before
/// the threshold, then the base wait doubled at each further failure, capped.
// uses-cert: stamp GOLD DEC7-43CF-0AB5-CED4
Delay expectedWaitAfter(std::uint32_t failures)
{
    if (failures < kBleFailuresBeforeWait) {
        return Delay{0};
    }
    Delay wait = kBleBaseWait;
    for (std::uint32_t step = kBleFailuresBeforeWait; step < failures; ++step) {
        wait = std::min(wait * 2, kBleMaxWait);
    }
    return wait;
}

}  // namespace

// uses-cert: stamp GOLD E175-C628-E133-1F30
TEST(BruteForceGuard, NoWaitBeforeTheThreshold)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait - 1, kStart);
    EXPECT_EQ(guard.remainingWait(at(kStart)), Delay{0});
}

// uses-cert: stamp GOLD 6079-827F-761C-EE5D
TEST(BruteForceGuard, ThresholdFailureWaitsOneMinute)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kStart);
    EXPECT_EQ(guard.remainingWait(at(kStart)), kBleBaseWait);
}

// uses-cert: stamp GOLD 9342-3ECF-34CC-7BDE
TEST(BruteForceGuard, FailureAfterTheThresholdDoublesTheWait)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait + 1, kStart);
    EXPECT_EQ(guard.remainingWait(at(kStart)), kBleBaseWait * 2);
}

// uses-cert: stamp GOLD 0418-3D41-6E3E-778F
TEST(BruteForceGuard, EachFailureMatchesTheDoublingUntilTheCap)
{
    BruteForceGuard guard;
    for (std::uint32_t failure = 1; failure <= kFailuresBeyondCap; ++failure) {
        guard.recordFailure(at(kStart));
        EXPECT_EQ(guard.remainingWait(at(kStart)), expectedWaitAfter(failure))
            << "after failure " << failure;
    }
}

// uses-cert: stamp GOLD EFA2-0918-14BA-EA33
TEST(BruteForceGuard, WaitStaysAtTheCapAfterManyFailures)
{
    BruteForceGuard guard;
    recordFailures(guard, kFailuresBeyondCap, kStart);
    EXPECT_EQ(guard.remainingWait(at(kStart)), kBleMaxWait);
}

// uses-cert: stamp GOLD 1071-07D4-B9E3-33EA
TEST(BruteForceGuard, WaitShrinksWithTimeAndReachesZero)
{
    const Delay halfWay{kBleBaseWait.value() / 2};
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kStart);
    EXPECT_EQ(guard.remainingWait(at(kStart + halfWay)),
              kBleBaseWait - halfWay);
    EXPECT_EQ(guard.remainingWait(at(kStart + kBleBaseWait)), Delay{0});
}

// uses-cert: stamp GOLD 4389-A102-B764-07A4
TEST(BruteForceGuard, SuccessClearsTheFailures)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kStart);
    guard.recordSuccess();
    EXPECT_EQ(guard.remainingWait(at(kStart)), Delay{0});
    recordFailures(guard, kBleFailuresBeforeWait - 1, kStart);
    EXPECT_EQ(guard.remainingWait(at(kStart)), Delay{0});
}

// uses-cert: stamp GOLD 5E68-027B-34B5-8370
TEST(BruteForceGuard, FailureAfterTheWaitStartsAWaitFromThatMoment)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kStart);
    guard.recordFailure(at(kBleBaseWait));
    EXPECT_EQ(guard.remainingWait(at(kBleBaseWait)), kBleBaseWait * 2);
}

/// Five failures at the first failure moment, then silence past the signed
/// 32-bit range measured from the end of the wait: no wait must be left.
// uses-cert: stamp GOLD 823F-D958-4BD2-E6AD
TEST(BruteForceGuard, WaitIsZeroAfterMoreThanTwoToTheThirtyOneMs)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kFirstFailure);
    EXPECT_EQ(guard.remainingWait(
                  at(kFirstFailure + kBleBaseWait + kLongAbsence)),
              Delay{0});
}

/// Thirty days without any attempt after a block: no wait is left.
// uses-cert: stamp GOLD E5E8-E552-2315-F425
TEST(BruteForceGuard, WaitIsZeroAfterThirtyDaysWithoutAttempts)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kFirstFailure);
    EXPECT_EQ(guard.remainingWait(at(kFirstFailure + kThirtyDays)), Delay{0});
}

/// A block that starts beyond the signed 32-bit range keeps its wait.
// uses-cert: stamp GOLD C959-81D2-77CF-5F00
TEST(BruteForceGuard, WaitIsRightBeyondTheSignedRange)
{
    const Delay start = kSignedRange;
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, start);
    EXPECT_EQ(guard.remainingWait(at(start + kElapsedInsideWait)),
              kBleBaseWait - kElapsedInsideWait);
    EXPECT_EQ(guard.remainingWait(at(start + kBleBaseWait)), Delay{0});
}

/// A block that starts beyond the 32-bit range keeps its wait exactly.
// uses-cert: stamp GOLD B5F1-BA24-9BE2-9C88
TEST(BruteForceGuard, WaitIsRightBeyondTheCounterWrap)
{
    const Delay start = kCounterWrap + kFirstFailure;
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, start);
    EXPECT_EQ(guard.remainingWait(at(start)), kBleBaseWait);
    EXPECT_EQ(guard.remainingWait(at(start + kElapsedInsideWait)),
              kBleBaseWait - kElapsedInsideWait);
}

/// A wait that starts below 2^32 ms and ends above it is still the whole wait.
// uses-cert: stamp GOLD 0932-717B-0329-C80F
TEST(BruteForceGuard, WaitThatCrossesTheCounterWrapIsWhole)
{
    const Delay start = kCounterWrap - kFirstFailure;
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, start);
    EXPECT_EQ(guard.remainingWait(at(start)), kBleBaseWait);
    EXPECT_EQ(guard.remainingWait(at(start + kElapsedInsideWait)),
              kBleBaseWait - kElapsedInsideWait);
    EXPECT_EQ(guard.remainingWait(at(start + kBleBaseWait)), Delay{0});
}

/// Two tasks use the guard at once, as the endpoint and the service do: the
/// failures of both are counted and the wait is the one of all of them.
// uses-cert: stamp GOLD BBDA-863C-C256-32DC
TEST(BruteForceGuard, TwoThreadsCountEveryFailure)
{
    BruteForceGuard guard;
    std::thread other([&guard] {
        recordFailures(guard, kBleFailuresBeforeWait, kStart);
    });

    recordFailures(guard, kBleFailuresBeforeWait, kStart);
    other.join();

    const std::uint32_t both = 2 * kBleFailuresBeforeWait;
    BruteForceGuard serial;
    recordFailures(serial, both, kStart);
    EXPECT_EQ(guard.remainingWait(at(kStart)),
              serial.remainingWait(at(kStart)));
}
