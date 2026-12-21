// uses-cert: stamp-file GOLD 2B57-F2DF-5031-192C
/// @file
/// Host tests of the brute-force guard: the wait grows after each failure.

#include <algorithm>
#include <cstdint>
#include <thread>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/brute_force_guard.hpp"
#include "brute_force_test_constants.hpp"

namespace {

using ble_maint::BruteForceGuard;
using ble_maint::kBleBaseWaitMs;
using ble_maint::kBleFailuresBeforeWait;
using ble_maint::kBleMaxWaitMs;
using ble_maint_test::kCounterWrapMs;
using ble_maint_test::kElapsedInsideWaitMs;
using ble_maint_test::kFailuresBeyondCap;
using ble_maint_test::kFirstFailureMs;
using ble_maint_test::kLongAbsenceMs;
using ble_maint_test::kSignedRangeMs;
using ble_maint_test::kThirtyDaysMs;

/// The moment every run of failures starts from.
constexpr std::uint64_t kStartMs = 0;

/// Records the given number of failed sessions, all at the same moment.
// uses-cert: stamp GOLD CEBB-1B6D-D82A-4BF8
void recordFailures(BruteForceGuard& guard, std::uint32_t count,
                    std::uint64_t nowMs)
{
    for (std::uint32_t index = 0; index < count; ++index) {
        guard.recordFailure(nowMs);
    }
}

/// Wait the guard must report after the given number of failures: none before
/// the threshold, then the base wait doubled at each further failure, capped.
// uses-cert: stamp GOLD B4A4-9E2A-BFA0-E527
std::uint32_t expectedWaitAfter(std::uint32_t failures)
{
    if (failures < kBleFailuresBeforeWait) {
        return 0U;
    }
    std::uint32_t wait = kBleBaseWaitMs;
    for (std::uint32_t step = kBleFailuresBeforeWait; step < failures; ++step) {
        wait = std::min(wait * 2, kBleMaxWaitMs);
    }
    return wait;
}

}  // namespace

// uses-cert: stamp GOLD 3F1C-6AC4-2067-D7DA
TEST(BruteForceGuard, NoWaitBeforeTheThreshold)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait - 1, kStartMs);
    EXPECT_EQ(guard.waitMs(kStartMs), 0U);
}

// uses-cert: stamp GOLD 30EE-EB90-631A-4EEF
TEST(BruteForceGuard, ThresholdFailureWaitsOneMinute)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kStartMs);
    EXPECT_EQ(guard.waitMs(kStartMs), kBleBaseWaitMs);
}

// uses-cert: stamp GOLD EE70-53A1-EF33-F87B
TEST(BruteForceGuard, FailureAfterTheThresholdDoublesTheWait)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait + 1, kStartMs);
    EXPECT_EQ(guard.waitMs(kStartMs), kBleBaseWaitMs * 2);
}

// uses-cert: stamp GOLD F3A8-393D-80AA-34DA
TEST(BruteForceGuard, EachFailureMatchesTheDoublingUntilTheCap)
{
    BruteForceGuard guard;
    for (std::uint32_t failure = 1; failure <= kFailuresBeyondCap; ++failure) {
        guard.recordFailure(kStartMs);
        EXPECT_EQ(guard.waitMs(kStartMs), expectedWaitAfter(failure))
            << "after failure " << failure;
    }
}

// uses-cert: stamp GOLD 665E-0022-F810-6264
TEST(BruteForceGuard, WaitStaysAtTheCapAfterManyFailures)
{
    BruteForceGuard guard;
    recordFailures(guard, kFailuresBeyondCap, kStartMs);
    EXPECT_EQ(guard.waitMs(kStartMs), kBleMaxWaitMs);
}

// uses-cert: stamp GOLD 471D-817E-A968-2562
TEST(BruteForceGuard, WaitShrinksWithTimeAndReachesZero)
{
    const std::uint32_t halfWayMs = kBleBaseWaitMs / 2;
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kStartMs);
    EXPECT_EQ(guard.waitMs(kStartMs + halfWayMs), kBleBaseWaitMs - halfWayMs);
    EXPECT_EQ(guard.waitMs(kStartMs + kBleBaseWaitMs), 0U);
}

// uses-cert: stamp GOLD 9C88-ABBE-7F00-AA67
TEST(BruteForceGuard, SuccessClearsTheFailures)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kStartMs);
    guard.recordSuccess();
    EXPECT_EQ(guard.waitMs(kStartMs), 0U);
    recordFailures(guard, kBleFailuresBeforeWait - 1, kStartMs);
    EXPECT_EQ(guard.waitMs(kStartMs), 0U);
}

// uses-cert: stamp GOLD E7B1-3C2D-24A3-D975
TEST(BruteForceGuard, FailureAfterTheWaitStartsAWaitFromThatMoment)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kStartMs);
    guard.recordFailure(kBleBaseWaitMs);
    EXPECT_EQ(guard.waitMs(kBleBaseWaitMs), kBleBaseWaitMs * 2);
}

/// Five failures at the first failure moment, then silence past the signed
/// 32-bit range measured from the end of the wait: no wait must be left.
// uses-cert: stamp GOLD 6BB5-A2F1-F8A7-C0E6
TEST(BruteForceGuard, WaitIsZeroAfterMoreThanTwoToTheThirtyOneMs)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kFirstFailureMs);
    EXPECT_EQ(guard.waitMs(kFirstFailureMs + kBleBaseWaitMs + kLongAbsenceMs),
              0U);
}

/// Thirty days without any attempt after a block: no wait is left.
// uses-cert: stamp GOLD 4969-CFEA-4F7C-C53C
TEST(BruteForceGuard, WaitIsZeroAfterThirtyDaysWithoutAttempts)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kFirstFailureMs);
    EXPECT_EQ(guard.waitMs(kFirstFailureMs + kThirtyDaysMs), 0U);
}

/// A block that starts beyond the signed 32-bit range keeps its wait.
// uses-cert: stamp GOLD 4D2F-F63F-EC4E-3CE9
TEST(BruteForceGuard, WaitIsRightBeyondTheSignedRange)
{
    const std::uint64_t startMs = kSignedRangeMs;
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, startMs);
    EXPECT_EQ(guard.waitMs(startMs + kElapsedInsideWaitMs),
              kBleBaseWaitMs - kElapsedInsideWaitMs);
    EXPECT_EQ(guard.waitMs(startMs + kBleBaseWaitMs), 0U);
}

/// A block that starts beyond the 32-bit range keeps its wait exactly.
// uses-cert: stamp GOLD 4AC9-9140-6CB2-74C6
TEST(BruteForceGuard, WaitIsRightBeyondTheCounterWrap)
{
    const std::uint64_t startMs = kCounterWrapMs + kFirstFailureMs;
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, startMs);
    EXPECT_EQ(guard.waitMs(startMs), kBleBaseWaitMs);
    EXPECT_EQ(guard.waitMs(startMs + kElapsedInsideWaitMs),
              kBleBaseWaitMs - kElapsedInsideWaitMs);
}

/// A wait that starts below 2^32 ms and ends above it is still the whole wait.
// uses-cert: stamp GOLD F855-4654-4323-3A98
TEST(BruteForceGuard, WaitThatCrossesTheCounterWrapIsWhole)
{
    const std::uint64_t startMs = kCounterWrapMs - kFirstFailureMs;
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, startMs);
    EXPECT_EQ(guard.waitMs(startMs), kBleBaseWaitMs);
    EXPECT_EQ(guard.waitMs(startMs + kElapsedInsideWaitMs),
              kBleBaseWaitMs - kElapsedInsideWaitMs);
    EXPECT_EQ(guard.waitMs(startMs + kBleBaseWaitMs), 0U);
}

/// Two tasks use the guard at once, as the endpoint and the service do: the
/// failures of both are counted and the wait is the one of all of them.
// uses-cert: stamp GOLD 7D4A-2087-004F-1254
TEST(BruteForceGuard, TwoThreadsCountEveryFailure)
{
    BruteForceGuard guard;
    std::thread other([&guard] {
        recordFailures(guard, kBleFailuresBeforeWait, kStartMs);
    });

    recordFailures(guard, kBleFailuresBeforeWait, kStartMs);
    other.join();

    const std::uint32_t both = 2 * kBleFailuresBeforeWait;
    BruteForceGuard serial;
    recordFailures(serial, both, kStartMs);
    EXPECT_EQ(guard.waitMs(kStartMs), serial.waitMs(kStartMs));
}
