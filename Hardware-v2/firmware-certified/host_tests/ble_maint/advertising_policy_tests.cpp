// uses-cert: stamp-file GOLD E294-7A68-D6D8-BB70
/// @file
/// Host tests of the advertising policy: when the maintenance BLE advertises.

#include <gtest/gtest.h>

#include "ble_maint/advertising_policy.hpp"
#include "ble_maint/ble_constants.hpp"

namespace {

using ble_maint::AdvertisingMode;
using ble_maint::AdvertisingPolicy;
using ble_maint::kAdvFastInterval;
using ble_maint::kAdvOffInterval;
using ble_maint::kAdvSlowInterval;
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

// uses-cert: stamp GOLD 509D-DD4D-0ECC-823F
TEST(AdvertisingPolicy, EachModeHasItsInterval)
{
    const AdvertisingPolicy policy;
    EXPECT_EQ(policy.interval(AdvertisingMode::Off), kAdvOffInterval);
    EXPECT_EQ(policy.interval(AdvertisingMode::Slow), kAdvSlowInterval);
    EXPECT_EQ(policy.interval(AdvertisingMode::Fast), kAdvFastInterval);
}

// uses-cert: stamp GOLD 5754-7501-813F-B4F0
TEST(AdvertisingPolicy, OffIsSilentAndFastIsFasterThanSlow)
{
    EXPECT_EQ(kAdvOffInterval, core::Delay<core::ms>{0});
    EXPECT_LT(kAdvFastInterval, kAdvSlowInterval);
}
