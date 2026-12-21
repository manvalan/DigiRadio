// uses-cert: stamp-file GOLD 6C90-7C3D-153E-C1E7
/// @file
/// Host tests of the rule of a board without Wi-Fi credentials.

#include <cstdint>
#include <limits>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/no_credentials_policy.hpp"
#include "test_constants.hpp"

namespace {

using boot::BleStatus;
using boot::CredentialPresence;
using boot::NoCredentialsVerdict;

/// A time hours after the start.
constexpr std::uint32_t kHoursLaterMs =
    std::numeric_limits<std::uint32_t>::max() / 2;

/// The states of the BLE that offer no way in.
constexpr BleStatus kNoWayStates[] = {
    BleStatus::NoPassword, BleStatus::RecordCorrupt,
    BleStatus::StoreUnreadable, BleStatus::TransportFailed,
    BleStatus::Stopped};

/// Verdict of a fresh policy after one look at the board.
// uses-cert: stamp GOLD F3B6-B348-070C-F1BC
NoCredentialsVerdict verdictAfter(CredentialPresence presence, BleStatus ble,
                                  std::uint32_t nowMs)
{
    boot::NoCredentialsPolicy policy{0};
    policy.observe(presence, ble, nowMs);
    return policy.verdict();
}

/// The delay is two minutes.
// uses-cert: stamp GOLD 55E5-3843-DF3D-82F2
TEST(NoCredentialsPolicy, DelayIsTwoMinutes)
{
    EXPECT_EQ(boot::kNoCredentialsSafeDelayMs,
              boot_test::kExpectedNoCredentialsDelayMs);
}

/// With credentials the board stays, whatever the BLE shows.
// uses-cert: stamp GOLD F980-4900-0BDD-A0B3
TEST(NoCredentialsPolicy, PresentCredentialsAlwaysStay)
{
    for (const BleStatus ble : kNoWayStates) {
        EXPECT_EQ(verdictAfter(CredentialPresence::Present, ble,
                               kHoursLaterMs),
                  NoCredentialsVerdict::Stay);
    }
}

/// A BLE that runs, open or waiting, keeps the board for hours.
// uses-cert: stamp GOLD 3958-E455-D5F0-7BAE
TEST(NoCredentialsPolicy, UsableBleStays)
{
    EXPECT_EQ(verdictAfter(CredentialPresence::Missing, BleStatus::Running,
                           kHoursLaterMs),
              NoCredentialsVerdict::Stay);
    EXPECT_EQ(verdictAfter(CredentialPresence::Missing, BleStatus::Locked,
                           kHoursLaterMs),
              NoCredentialsVerdict::Stay);
}

/// A BLE not checked yet is waited for.
// uses-cert: stamp GOLD 503A-9130-B475-A3D8
TEST(NoCredentialsPolicy, UnknownBleStays)
{
    EXPECT_EQ(verdictAfter(CredentialPresence::Missing, BleStatus::NotStarted,
                           kHoursLaterMs),
              NoCredentialsVerdict::Stay);
}

/// Just before the delay the board stays.
// uses-cert: stamp GOLD EA02-4846-B4DF-4325
TEST(NoCredentialsPolicy, NoWayStaysBeforeTheDelay)
{
    EXPECT_EQ(verdictAfter(CredentialPresence::Missing, BleStatus::NoPassword,
                           boot::kNoCredentialsSafeDelayMs - 1),
              NoCredentialsVerdict::Stay);
}

/// At the delay, every state with no way in leaves for safe.
// uses-cert: stamp GOLD 21A0-1E7F-8FFD-32D5
TEST(NoCredentialsPolicy, NoWayGoesToSafeAtTheDelay)
{
    for (const BleStatus ble : kNoWayStates) {
        EXPECT_EQ(verdictAfter(CredentialPresence::Missing, ble,
                               boot::kNoCredentialsSafeDelayMs),
                  NoCredentialsVerdict::GoToSafe);
    }
}

/// The delay is measured across the wrap of the 32-bit uptime.
// uses-cert: stamp GOLD 9D34-5FDB-C126-6789
TEST(NoCredentialsPolicy, DelaySurvivesTheWrap)
{
    const std::uint32_t start = std::numeric_limits<std::uint32_t>::max() -
                                boot::kNoCredentialsSafeDelayMs / 2;
    boot::NoCredentialsPolicy policy{start};
    policy.observe(CredentialPresence::Missing, BleStatus::NoPassword,
                   start + boot::kNoCredentialsSafeDelayMs - 1);
    EXPECT_EQ(policy.verdict(), NoCredentialsVerdict::Stay);
    policy.observe(CredentialPresence::Missing, BleStatus::NoPassword,
                   start + boot::kNoCredentialsSafeDelayMs);
    EXPECT_EQ(policy.verdict(), NoCredentialsVerdict::GoToSafe);
}

/// The decision is not taken back.
// uses-cert: stamp GOLD 0DD4-0B00-C2C4-A106
TEST(NoCredentialsPolicy, GoToSafeStays)
{
    boot::NoCredentialsPolicy policy{0};
    policy.observe(CredentialPresence::Missing, BleStatus::NoPassword,
                   boot::kNoCredentialsSafeDelayMs);
    policy.observe(CredentialPresence::Present, BleStatus::Running, 0);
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
