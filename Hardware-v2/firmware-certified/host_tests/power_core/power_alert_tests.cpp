// uses-cert: stamp-file GOLD 475D-D162-F931-2966
/// @file
/// Host tests of the debounced PWR_ALERT line.

#include <gtest/gtest.h>

#include "fake_gpio_pin.hpp"
#include "power/power_alert.hpp"
#include "power/power_constants.hpp"
#include "power_chapter_test_constants.hpp"

namespace {

using platform_test::FakeGpioPin;
using power::AlertState;
using power_test::kExpectedDebounceMs;
using power_test::kStartMs;

constexpr core::PinLevel kLow = core::PinLevel::Low;
constexpr core::PinLevel kHigh = core::PinLevel::High;

/// An alert on a fake line that idles high.
// uses-cert: stamp GOLD 66D6-6E6D-4AA1-7BAF
struct AlertRig {
    // uses-cert: stamp GOLD 2616-7327-A373-2A11
    AlertRig() { pin.setInputLevel(core::PinLevel::High); }

    /// Samples with the line at the level.
    // uses-cert: stamp GOLD 07CD-F3F5-EF21-0C33
    void at(core::PinLevel level, std::uint32_t nowMs)
    {
        pin.setInputLevel(level);
        alert.sample(nowMs);
    }

    FakeGpioPin pin;
    power::PowerAlert alert{pin};
};

}  // namespace

// uses-cert: stamp GOLD 6853-BFDF-DD83-CD78
TEST(PowerAlert, UsesTheDebounceTime)
{
    EXPECT_EQ(power::kAlertDebounce.value(), kExpectedDebounceMs);
}

// uses-cert: stamp GOLD 4394-9150-AD32-0777
TEST(PowerAlert, IsUnknownBeforeTheFirstSample)
{
    AlertRig rig;
    EXPECT_EQ(rig.alert.state(), AlertState::Unknown);
    EXPECT_FALSE(rig.alert.active());
}

// uses-cert: stamp GOLD 2807-01FB-F8EF-3BE0
TEST(PowerAlert, IgnoresAShortLowPulse)
{
    AlertRig rig;
    rig.at(kHigh, kStartMs);
    rig.at(kLow, kStartMs + 1);
    rig.at(kLow, kStartMs + kExpectedDebounceMs);
    EXPECT_EQ(rig.alert.state(), AlertState::Idle);
    rig.at(kHigh, kStartMs + kExpectedDebounceMs + 1);
    rig.at(kLow, kStartMs + kExpectedDebounceMs + 2);
    EXPECT_EQ(rig.alert.state(), AlertState::Idle);
}

// uses-cert: stamp GOLD DF1D-BAEB-74B5-3A27
TEST(PowerAlert, IsActiveAfterAStableLow)
{
    AlertRig rig;
    rig.at(kHigh, kStartMs);
    rig.at(kLow, kStartMs);
    rig.at(kLow, kStartMs + kExpectedDebounceMs);
    EXPECT_EQ(rig.alert.state(), AlertState::Active);
    EXPECT_TRUE(rig.alert.active());
}

// uses-cert: stamp GOLD 593A-B62C-CBC5-33AC
TEST(PowerAlert, StaysUnknownWhileTheFirstLowIsNotStable)
{
    AlertRig rig;
    rig.at(kLow, kStartMs);
    EXPECT_EQ(rig.alert.state(), AlertState::Unknown);
}

// uses-cert: stamp GOLD D71B-A18A-FCD2-04BB
TEST(PowerAlert, GoesIdleWhenTheLineIsBackHigh)
{
    AlertRig rig;
    rig.at(kLow, kStartMs);
    rig.at(kLow, kStartMs + kExpectedDebounceMs);
    rig.at(kHigh, kStartMs + kExpectedDebounceMs + 1);
    EXPECT_EQ(rig.alert.state(), AlertState::Idle);
}

// uses-cert: stamp GOLD 3B42-6424-044C-24C1
TEST(PowerAlert, IsUnknownOnAReadErrorAndRestartsTheDebounce)
{
    AlertRig rig;
    rig.at(kLow, kStartMs);
    rig.pin.failNext(platform::PlatformError::Driver);
    rig.alert.sample(kStartMs + 1);
    EXPECT_EQ(rig.alert.state(), AlertState::Unknown);
    rig.alert.sample(kStartMs + kExpectedDebounceMs);
    EXPECT_EQ(rig.alert.state(), AlertState::Unknown);
}

// uses-cert: stamp GOLD B7EB-D3F4-A392-F287
TEST(PowerAlert, MeasuresTheTimeAcrossAClockWrap)
{
    AlertRig rig;
    rig.at(kLow, power_test::kBeforeWrapMs);
    rig.at(kLow, power_test::kBeforeWrapMs + kExpectedDebounceMs);
    EXPECT_EQ(rig.alert.state(), AlertState::Active);
}
