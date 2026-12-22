// uses-cert: stamp-file GOLD 5508-9A8B-A414-E92C
/// @file
/// Host tests of the rule of a board without Wi-Fi credentials.

#include <cstdint>
#include <limits>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/no_credentials_policy.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

using boot::BleStatus;
using boot::CredentialPresence;
using boot::NoCredentialsVerdict;

/// A time hours after the start.
constexpr core::Delay<core::ms> kHoursLater{
    std::numeric_limits<std::uint32_t>::max() / 2};

/// The states of the BLE that offer no way in.
constexpr BleStatus kNoWayStates[] = {
    BleStatus::NoPassword, BleStatus::RecordCorrupt,
    BleStatus::StoreUnreadable, BleStatus::Stopped};

/// No failed attempt to bring up the stack.
constexpr boot::BleFailureCount kNoFailure = 0;

/// Verdict of a fresh policy, without credentials, on a stack that failed the
/// given number of times in a row.
// uses-cert: stamp GOLD 2114-230D-5E3F-69FB
NoCredentialsVerdict verdictOnFailedStack(boot::BleFailureCount failures,
                                          core::Delay<core::ms> now)
{
    boot::NoCredentialsPolicy policy{at(core::Delay<core::ms>{0})};
    policy.observe(CredentialPresence::Missing, BleStatus::TransportFailed,
                   failures, at(now));
    return policy.verdict();
}

/// Verdict of a fresh policy after one look at the board.
// uses-cert: stamp GOLD 05C1-F065-746F-5E0A
NoCredentialsVerdict verdictAfter(CredentialPresence presence, BleStatus ble,
                                  core::Delay<core::ms> now)
{
    boot::NoCredentialsPolicy policy{at(core::Delay<core::ms>{0})};
    policy.observe(presence, ble, kNoFailure, at(now));
    return policy.verdict();
}

/// The delay is two minutes.
// uses-cert: stamp GOLD 6F2E-92A2-8438-B540
TEST(NoCredentialsPolicy, DelayIsTwoMinutes)
{
    EXPECT_EQ(boot::kNoCredentialsSafeDelay,
              boot_test::kExpectedNoCredentialsDelay);
}

/// With credentials the board stays, whatever the BLE shows.
// uses-cert: stamp GOLD 810F-9057-C575-63DE
TEST(NoCredentialsPolicy, PresentCredentialsAlwaysStay)
{
    for (const BleStatus ble : kNoWayStates) {
        EXPECT_EQ(verdictAfter(CredentialPresence::Present, ble,
                               kHoursLater),
                  NoCredentialsVerdict::Stay);
    }
}

/// A BLE that runs, open or waiting, keeps the board for hours.
// uses-cert: stamp GOLD BC3F-1F17-DE82-83A8
TEST(NoCredentialsPolicy, UsableBleStays)
{
    EXPECT_EQ(verdictAfter(CredentialPresence::Missing, BleStatus::Running,
                           kHoursLater),
              NoCredentialsVerdict::Stay);
    EXPECT_EQ(verdictAfter(CredentialPresence::Missing, BleStatus::Locked,
                           kHoursLater),
              NoCredentialsVerdict::Stay);
}

/// A BLE not checked yet is waited for.
// uses-cert: stamp GOLD 0F22-0059-2855-3989
TEST(NoCredentialsPolicy, UnknownBleStays)
{
    EXPECT_EQ(verdictAfter(CredentialPresence::Missing, BleStatus::NotStarted,
                           kHoursLater),
              NoCredentialsVerdict::Stay);
}

/// Just before the delay the board stays.
// uses-cert: stamp GOLD 6344-5564-E295-7370
TEST(NoCredentialsPolicy, NoWayStaysBeforeTheDelay)
{
    EXPECT_EQ(verdictAfter(CredentialPresence::Missing, BleStatus::NoPassword,
                           boot::kNoCredentialsSafeDelay -
                               core::Delay<core::ms>{1}),
              NoCredentialsVerdict::Stay);
}

/// At the delay, every state with no way in leaves for safe.
// uses-cert: stamp GOLD E983-21F1-E208-D50C
TEST(NoCredentialsPolicy, NoWayGoesToSafeAtTheDelay)
{
    for (const BleStatus ble : kNoWayStates) {
        EXPECT_EQ(verdictAfter(CredentialPresence::Missing, ble,
                               boot::kNoCredentialsSafeDelay),
                  NoCredentialsVerdict::GoToSafe);
    }
}

/// One or two failed attempts are still being retried: the board stays, at
/// the delay and hours later.
// uses-cert: stamp GOLD A994-98A0-58E0-C06F
TEST(NoCredentialsPolicy, RetriedStackStays)
{
    for (boot::BleFailureCount failures = 1;
         failures < boot_test::kExpectedBleDownAfterFailures; ++failures) {
        EXPECT_EQ(verdictOnFailedStack(failures,
                                       boot::kNoCredentialsSafeDelay),
                  NoCredentialsVerdict::Stay);
        EXPECT_EQ(verdictOnFailedStack(failures, kHoursLater),
                  NoCredentialsVerdict::Stay);
    }
}

/// From the third failure in a row the stack is down: the board leaves at the
/// delay.
// uses-cert: stamp GOLD ABC2-8D8D-83A9-F73C
TEST(NoCredentialsPolicy, StackDownGoesToSafeAtTheDelay)
{
    constexpr auto down = boot_test::kExpectedBleDownAfterFailures;
    EXPECT_EQ(boot::kBleDownAfterFailures, down);
    EXPECT_EQ(verdictOnFailedStack(down, boot::kNoCredentialsSafeDelay -
                                             core::Delay<core::ms>{1}),
              NoCredentialsVerdict::Stay);
    EXPECT_EQ(verdictOnFailedStack(down, boot::kNoCredentialsSafeDelay),
              NoCredentialsVerdict::GoToSafe);
    EXPECT_EQ(verdictOnFailedStack(down + 1, kHoursLater),
              NoCredentialsVerdict::GoToSafe);
}

/// The delay is measured across 2^32 ms, where a 32-bit uptime would wrap.
// uses-cert: stamp GOLD 63BA-30BD-2314-9A9F
TEST(NoCredentialsPolicy, DelayHoldsPastThirtyTwoBits)
{
    const auto start = at(core::Delay<core::ms>{
        std::numeric_limits<std::uint32_t>::max()});
    const auto due = start + boot::kNoCredentialsSafeDelay;
    ASSERT_GT(due, start);
    boot::NoCredentialsPolicy policy{start};
    policy.observe(CredentialPresence::Missing, BleStatus::NoPassword,
                   kNoFailure, due - core::Delay<core::ms>{1});
    EXPECT_EQ(policy.verdict(), NoCredentialsVerdict::Stay);
    policy.observe(CredentialPresence::Missing, BleStatus::NoPassword,
                   kNoFailure, due);
    EXPECT_EQ(policy.verdict(), NoCredentialsVerdict::GoToSafe);
}

/// The decision is not taken back.
// uses-cert: stamp GOLD 433B-73E4-0AF9-12A9
TEST(NoCredentialsPolicy, GoToSafeStays)
{
    boot::NoCredentialsPolicy policy{at(core::Delay<core::ms>{0})};
    policy.observe(CredentialPresence::Missing, BleStatus::NoPassword,
                   kNoFailure, at(boot::kNoCredentialsSafeDelay));
    policy.observe(CredentialPresence::Present, BleStatus::Running,
                   kNoFailure, at(core::Delay<core::ms>{0}));
    EXPECT_EQ(policy.verdict(), NoCredentialsVerdict::GoToSafe);
}

/// The cell starts at Present and keeps what is published.
// uses-cert: stamp GOLD 7AFC-FE53-2177-160E
TEST(CredentialPresenceCell, KeepsWhatIsPublished)
{
    boot::CredentialPresenceCell cell;
    EXPECT_EQ(cell.get(), CredentialPresence::Present);
    cell.set(CredentialPresence::Missing);
    EXPECT_EQ(cell.get(), CredentialPresence::Missing);
}

}  // namespace
