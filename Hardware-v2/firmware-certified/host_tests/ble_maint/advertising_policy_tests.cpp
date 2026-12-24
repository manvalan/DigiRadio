// uses-cert: stamp-file GOLD 0A91-078A-55B2-E1FF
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

// uses-cert: stamp GOLD 7192-4F75-7FC4-7A6F
TEST(AdvertisingPolicy, AbsentPasswordNeverAdvertisesWhateverTheLink)
{
    const AdvertisingPolicy policy;
    EXPECT_EQ(policy.modeFor(PasswordState::Absent, LinkState::Down),
              AdvertisingMode::Off);
    EXPECT_EQ(policy.modeFor(PasswordState::Absent, LinkState::Up),
              AdvertisingMode::Off);
}

// uses-cert: stamp GOLD 71C4-2DDB-526A-B755
TEST(AdvertisingPolicy, PresentPasswordWithWifiUpAdvertisesSlowly)
{
    const AdvertisingPolicy policy;
    EXPECT_EQ(policy.modeFor(PasswordState::Present, LinkState::Up),
              AdvertisingMode::Slow);
}

// uses-cert: stamp GOLD E774-7AEA-19D0-1B9A
TEST(AdvertisingPolicy, PresentPasswordWithWifiDownAdvertisesFast)
{
    const AdvertisingPolicy policy;
    EXPECT_EQ(policy.modeFor(PasswordState::Present, LinkState::Down),
              AdvertisingMode::Fast);
}

// uses-cert: stamp GOLD 2BBE-ACD0-286F-61F0
TEST(AdvertisingPolicy, EachModeHasItsInterval)
{
    const AdvertisingPolicy policy;
    EXPECT_EQ(policy.interval(AdvertisingMode::Off), kAdvOffInterval);
    EXPECT_EQ(policy.interval(AdvertisingMode::Slow), kAdvSlowInterval);
    EXPECT_EQ(policy.interval(AdvertisingMode::Fast), kAdvFastInterval);
}

// uses-cert: stamp GOLD 33AC-CDF9-E5D3-D180
TEST(AdvertisingPolicy, OffIsSilentAndFastIsFasterThanSlow)
{
    EXPECT_EQ(kAdvOffInterval, core::Delay<core::ms>{0});
    EXPECT_LT(kAdvFastInterval, kAdvSlowInterval);
}
