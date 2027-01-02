// uses-cert: stamp-file GOLD 19A7-60B7-2D40-DF4B
/// @file
/// Host tests of the advertising policy: the maintenance BLE advertises only
/// with a password and an open window.

#include <gtest/gtest.h>

#include "ble_maint/advertising_policy.hpp"
#include "ble_maint/ble_constants.hpp"

namespace {

using ble_maint::AdvertisingMode;
using ble_maint::AdvertisingPolicy;
using ble_maint::kAdvFastInterval;
using ble_maint::kAdvOffInterval;
using ble_maint::PasswordState;
using ble_maint::WindowState;

}  // namespace

// uses-cert: stamp GOLD D23A-0A01-A69A-20BA
TEST(AdvertisingPolicy, AbsentPasswordNeverAdvertisesWhateverTheWindow)
{
    const AdvertisingPolicy policy;
    EXPECT_EQ(policy.modeFor(PasswordState::Absent, WindowState::Closed),
              AdvertisingMode::Off);
    EXPECT_EQ(policy.modeFor(PasswordState::Absent, WindowState::Open),
              AdvertisingMode::Off);
}

// uses-cert: stamp GOLD 7DF5-B615-E2E0-3EDF
TEST(AdvertisingPolicy, AClosedWindowDoesNotAdvertise)
{
    const AdvertisingPolicy policy;
    EXPECT_EQ(policy.modeFor(PasswordState::Present, WindowState::Closed),
              AdvertisingMode::Off);
}

// uses-cert: stamp GOLD BF9C-1B33-FB62-6CC8
TEST(AdvertisingPolicy, AnOpenWindowAdvertisesFast)
{
    const AdvertisingPolicy policy;
    EXPECT_EQ(policy.modeFor(PasswordState::Present, WindowState::Open),
              AdvertisingMode::Fast);
}

// uses-cert: stamp GOLD 45E6-4E69-0F3C-ECB7
TEST(AdvertisingPolicy, EachModeHasItsInterval)
{
    const AdvertisingPolicy policy;
    EXPECT_EQ(policy.interval(AdvertisingMode::Off), kAdvOffInterval);
    EXPECT_EQ(policy.interval(AdvertisingMode::Fast), kAdvFastInterval);
}

// uses-cert: stamp GOLD 3D33-4F06-670C-CDC1
TEST(AdvertisingPolicy, OffIsSilentAndFastSpeaks)
{
    EXPECT_EQ(kAdvOffInterval, core::Delay<core::ms>{0});
    EXPECT_GT(kAdvFastInterval, kAdvOffInterval);
}
