// uses-cert: stamp-file GOLD DEC8-9C30-49A3-C2BF
/// @file
/// Host tests of the advertising policy: when the maintenance BLE advertises.

#include <gtest/gtest.h>

#include "ble_maint/advertising_policy.hpp"
#include "ble_maint/ble_constants.hpp"

namespace {

using ble_maint::AdvertisingMode;
using ble_maint::AdvertisingPolicy;
using ble_maint::kAdvFastIntervalMs;
using ble_maint::kAdvOffIntervalMs;
using ble_maint::kAdvSlowIntervalMs;
using ble_maint::LinkState;
using ble_maint::PasswordState;

}  // namespace

// uses-cert: stamp GOLD 87A3-DBD6-A7D2-C7F9
TEST(AdvertisingPolicy, AbsentPasswordNeverAdvertisesWhateverTheLink)
{
    const AdvertisingPolicy policy;
    EXPECT_EQ(policy.modeFor(PasswordState::Absent, LinkState::Down),
              AdvertisingMode::Off);
    EXPECT_EQ(policy.modeFor(PasswordState::Absent, LinkState::Up),
              AdvertisingMode::Off);
}

// uses-cert: stamp GOLD 1688-4C49-096E-DC6E
TEST(AdvertisingPolicy, PresentPasswordWithWifiUpAdvertisesSlowly)
{
    const AdvertisingPolicy policy;
    EXPECT_EQ(policy.modeFor(PasswordState::Present, LinkState::Up),
              AdvertisingMode::Slow);
}

// uses-cert: stamp GOLD CEB4-67B5-76F3-C521
TEST(AdvertisingPolicy, PresentPasswordWithWifiDownAdvertisesFast)
{
    const AdvertisingPolicy policy;
    EXPECT_EQ(policy.modeFor(PasswordState::Present, LinkState::Down),
              AdvertisingMode::Fast);
}

// uses-cert: stamp GOLD 6012-A1AB-A799-CCEC
TEST(AdvertisingPolicy, EachModeHasItsInterval)
{
    const AdvertisingPolicy policy;
    EXPECT_EQ(policy.intervalMs(AdvertisingMode::Off), kAdvOffIntervalMs);
    EXPECT_EQ(policy.intervalMs(AdvertisingMode::Slow), kAdvSlowIntervalMs);
    EXPECT_EQ(policy.intervalMs(AdvertisingMode::Fast), kAdvFastIntervalMs);
}

// uses-cert: stamp GOLD F685-B7A9-7C90-0732
TEST(AdvertisingPolicy, OffIsSilentAndFastIsFasterThanSlow)
{
    EXPECT_EQ(kAdvOffIntervalMs, 0U);
    EXPECT_LT(kAdvFastIntervalMs, kAdvSlowIntervalMs);
}
