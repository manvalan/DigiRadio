// uses-cert: stamp-file GOLD CE78-BE0D-D9B3-F01E
/// @file
/// Host tests of the brute-force guard: the wait grows after each failure.

#include <algorithm>
#include <cstdint>
#include <limits>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/brute_force_guard.hpp"
#include "brute_force_test_constants.hpp"

namespace {

using ble_maint::BruteForceGuard;
using ble_maint::kBleBaseWaitMs;
using ble_maint::kBleFailuresBeforeWait;
using ble_maint::kBleMaxWaitMs;
using ble_maint_test::kElapsedAcrossWrapMs;
using ble_maint_test::kFailuresBeyondCap;
using ble_maint_test::kNearWrapMs;

/// The moment every run of failures starts from.
constexpr std::uint32_t kStartMs = 0;

/// Largest value of the millisecond counter, the one before it wraps.
constexpr std::uint32_t kCounterMax = std::numeric_limits<std::uint32_t>::max();

/// Records the given number of failed sessions, all at the same moment.
// uses-cert: stamp GOLD 4014-6033-77BA-79B8
void recordFailures(BruteForceGuard& guard, std::uint32_t count,
                    std::uint32_t nowMs)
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

// uses-cert: stamp GOLD ED8F-1CC4-F6A0-58C6
TEST(BruteForceGuard, WaitIsRightAcrossTheMillisecondCounterWrap)
{
    const std::uint32_t startMs = kCounterMax - kNearWrapMs;
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, startMs);
    EXPECT_EQ(guard.waitMs(startMs), kBleBaseWaitMs);
    EXPECT_EQ(guard.waitMs(startMs + kElapsedAcrossWrapMs),
              kBleBaseWaitMs - kElapsedAcrossWrapMs);
    EXPECT_EQ(guard.waitMs(startMs + kBleBaseWaitMs), 0U);
}
