// uses-cert: stamp-file GOLD 905F-5DA9-6746-6FA4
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
// uses-cert: stamp GOLD D0DC-15EC-8E19-E56B
void recordFailures(BruteForceGuard& guard, std::uint32_t count,
                    Delay now)
{
    for (std::uint32_t index = 0; index < count; ++index) {
        guard.recordFailure(at(now));
    }
}

/// Wait the guard must report after the given number of failures: none before
/// the threshold, then the base wait doubled at each further failure, capped.
// uses-cert: stamp GOLD 0BC6-CD42-BACC-108B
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

// uses-cert: stamp GOLD 818B-51A3-371A-A857
TEST(BruteForceGuard, NoWaitBeforeTheThreshold)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait - 1, kStart);
    EXPECT_EQ(guard.remainingWait(at(kStart)), Delay{0});
}

// uses-cert: stamp GOLD 8258-9BB4-E8AA-B14A
TEST(BruteForceGuard, ThresholdFailureWaitsOneMinute)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kStart);
    EXPECT_EQ(guard.remainingWait(at(kStart)), kBleBaseWait);
}

// uses-cert: stamp GOLD 1774-124D-C1EF-D400
TEST(BruteForceGuard, FailureAfterTheThresholdDoublesTheWait)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait + 1, kStart);
    EXPECT_EQ(guard.remainingWait(at(kStart)), kBleBaseWait * 2);
}

// uses-cert: stamp GOLD 1635-D937-41C4-8F36
TEST(BruteForceGuard, EachFailureMatchesTheDoublingUntilTheCap)
{
    BruteForceGuard guard;
    for (std::uint32_t failure = 1; failure <= kFailuresBeyondCap; ++failure) {
        guard.recordFailure(at(kStart));
        EXPECT_EQ(guard.remainingWait(at(kStart)), expectedWaitAfter(failure))
            << "after failure " << failure;
    }
}

// uses-cert: stamp GOLD 8EF6-E1F4-314E-C302
TEST(BruteForceGuard, WaitStaysAtTheCapAfterManyFailures)
{
    BruteForceGuard guard;
    recordFailures(guard, kFailuresBeyondCap, kStart);
    EXPECT_EQ(guard.remainingWait(at(kStart)), kBleMaxWait);
}

// uses-cert: stamp GOLD 906B-B3AA-7D12-8930
TEST(BruteForceGuard, WaitShrinksWithTimeAndReachesZero)
{
    const Delay halfWay{kBleBaseWait.value() / 2};
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kStart);
    EXPECT_EQ(guard.remainingWait(at(kStart + halfWay)),
              kBleBaseWait - halfWay);
    EXPECT_EQ(guard.remainingWait(at(kStart + kBleBaseWait)), Delay{0});
}

// uses-cert: stamp GOLD 12DA-3B86-E0DC-C369
TEST(BruteForceGuard, SuccessClearsTheFailures)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kStart);
    guard.recordSuccess();
    EXPECT_EQ(guard.remainingWait(at(kStart)), Delay{0});
    recordFailures(guard, kBleFailuresBeforeWait - 1, kStart);
    EXPECT_EQ(guard.remainingWait(at(kStart)), Delay{0});
}

// uses-cert: stamp GOLD EFB1-1F7D-A03B-1E3F
TEST(BruteForceGuard, FailureAfterTheWaitStartsAWaitFromThatMoment)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kStart);
    guard.recordFailure(at(kBleBaseWait));
    EXPECT_EQ(guard.remainingWait(at(kBleBaseWait)), kBleBaseWait * 2);
}

/// Five failures at the first failure moment, then silence past the signed
/// 32-bit range measured from the end of the wait: no wait must be left.
// uses-cert: stamp GOLD 5956-1C0F-26BC-E192
TEST(BruteForceGuard, WaitIsZeroAfterMoreThanTwoToTheThirtyOneMs)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kFirstFailure);
    EXPECT_EQ(guard.remainingWait(
                  at(kFirstFailure + kBleBaseWait + kLongAbsence)),
              Delay{0});
}

/// Thirty days without any attempt after a block: no wait is left.
// uses-cert: stamp GOLD 44EF-2D6C-E455-151C
TEST(BruteForceGuard, WaitIsZeroAfterThirtyDaysWithoutAttempts)
{
    BruteForceGuard guard;
    recordFailures(guard, kBleFailuresBeforeWait, kFirstFailure);
    EXPECT_EQ(guard.remainingWait(at(kFirstFailure + kThirtyDays)), Delay{0});
}

/// A block that starts beyond the signed 32-bit range keeps its wait.
// uses-cert: stamp GOLD AE97-C1A2-1846-8F1E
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
// uses-cert: stamp GOLD C00E-A0D4-ED4E-45C6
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
// uses-cert: stamp GOLD C626-6E61-6ED0-9CC4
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
// uses-cert: stamp GOLD E9FE-08A1-BA1D-C965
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
