// uses-cert: stamp-file GOLD 799A-0C8B-E98D-45A2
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
    BleStatus::StoreUnreadable, BleStatus::TransportFailed,
    BleStatus::Stopped};

/// Verdict of a fresh policy after one look at the board.
// uses-cert: stamp GOLD 3B07-0493-176D-9861
NoCredentialsVerdict verdictAfter(CredentialPresence presence, BleStatus ble,
                                  core::Delay<core::ms> now)
{
    boot::NoCredentialsPolicy policy{at(core::Delay<core::ms>{0})};
    policy.observe(presence, ble, at(now));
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

/// The delay is measured across 2^32 ms, where a 32-bit uptime would wrap.
// uses-cert: stamp GOLD 1B53-BFB5-09FB-6AB4
TEST(NoCredentialsPolicy, DelayHoldsPastThirtyTwoBits)
{
    const auto start = at(core::Delay<core::ms>{
        std::numeric_limits<std::uint32_t>::max()});
    const auto due = start + boot::kNoCredentialsSafeDelay;
    ASSERT_GT(due, start);
    boot::NoCredentialsPolicy policy{start};
    policy.observe(CredentialPresence::Missing, BleStatus::NoPassword,
                   due - core::Delay<core::ms>{1});
    EXPECT_EQ(policy.verdict(), NoCredentialsVerdict::Stay);
    policy.observe(CredentialPresence::Missing, BleStatus::NoPassword, due);
    EXPECT_EQ(policy.verdict(), NoCredentialsVerdict::GoToSafe);
}

/// The decision is not taken back.
// uses-cert: stamp GOLD 70B0-050E-4E04-C761
TEST(NoCredentialsPolicy, GoToSafeStays)
{
    boot::NoCredentialsPolicy policy{at(core::Delay<core::ms>{0})};
    policy.observe(CredentialPresence::Missing, BleStatus::NoPassword,
                   at(boot::kNoCredentialsSafeDelay));
    policy.observe(CredentialPresence::Present, BleStatus::Running,
                   at(core::Delay<core::ms>{0}));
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
