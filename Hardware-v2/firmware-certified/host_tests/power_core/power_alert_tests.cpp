// uses-cert: stamp-file GOLD 1E47-F292-2064-A657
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

/// An alert on a fake line that idles high.
// uses-cert: stamp GOLD 0CAA-5BBC-3C7F-6FCA
struct AlertRig {
    // uses-cert: stamp GOLD 9F6B-0638-12B7-C81D
    AlertRig() { pin.setInputLevel(1); }

    /// Samples with the line at the level.
    // uses-cert: stamp GOLD A38E-306B-AF03-4407
    void at(std::uint8_t level, std::uint32_t nowMs)
    {
        pin.setInputLevel(level);
        alert.sample(nowMs);
    }

    FakeGpioPin pin;
    power::PowerAlert alert{pin};
};

}  // namespace

// uses-cert: stamp GOLD 09A3-700E-F0BC-6017
TEST(PowerAlert, UsesTheDebounceTime)
{
    EXPECT_EQ(power::kAlertDebounceMs, kExpectedDebounceMs);
}

// uses-cert: stamp GOLD 4394-9150-AD32-0777
TEST(PowerAlert, IsUnknownBeforeTheFirstSample)
{
    AlertRig rig;
    EXPECT_EQ(rig.alert.state(), AlertState::Unknown);
    EXPECT_FALSE(rig.alert.active());
}

// uses-cert: stamp GOLD 2D84-5590-722D-B0DE
TEST(PowerAlert, IgnoresAShortLowPulse)
{
    AlertRig rig;
    rig.at(1, kStartMs);
    rig.at(0, kStartMs + 1);
    rig.at(0, kStartMs + kExpectedDebounceMs);
    EXPECT_EQ(rig.alert.state(), AlertState::Idle);
    rig.at(1, kStartMs + kExpectedDebounceMs + 1);
    rig.at(0, kStartMs + kExpectedDebounceMs + 2);
    EXPECT_EQ(rig.alert.state(), AlertState::Idle);
}

// uses-cert: stamp GOLD DF9B-7FC0-9A62-A6E6
TEST(PowerAlert, IsActiveAfterAStableLow)
{
    AlertRig rig;
    rig.at(1, kStartMs);
    rig.at(0, kStartMs);
    rig.at(0, kStartMs + kExpectedDebounceMs);
    EXPECT_EQ(rig.alert.state(), AlertState::Active);
    EXPECT_TRUE(rig.alert.active());
}

// uses-cert: stamp GOLD 2520-9E55-E1AC-F53D
TEST(PowerAlert, StaysUnknownWhileTheFirstLowIsNotStable)
{
    AlertRig rig;
    rig.at(0, kStartMs);
    EXPECT_EQ(rig.alert.state(), AlertState::Unknown);
}

// uses-cert: stamp GOLD 1323-A601-E530-DC8B
TEST(PowerAlert, GoesIdleWhenTheLineIsBackHigh)
{
    AlertRig rig;
    rig.at(0, kStartMs);
    rig.at(0, kStartMs + kExpectedDebounceMs);
    rig.at(1, kStartMs + kExpectedDebounceMs + 1);
    EXPECT_EQ(rig.alert.state(), AlertState::Idle);
}

// uses-cert: stamp GOLD D7A3-3817-B9C3-D996
TEST(PowerAlert, IsUnknownOnAReadErrorAndRestartsTheDebounce)
{
    AlertRig rig;
    rig.at(0, kStartMs);
    rig.pin.failNext(platform::PlatformError::Driver);
    rig.alert.sample(kStartMs + 1);
    EXPECT_EQ(rig.alert.state(), AlertState::Unknown);
    rig.alert.sample(kStartMs + kExpectedDebounceMs);
    EXPECT_EQ(rig.alert.state(), AlertState::Unknown);
}

// uses-cert: stamp GOLD 224E-A4B2-D450-E2AA
TEST(PowerAlert, MeasuresTheTimeAcrossAClockWrap)
{
    AlertRig rig;
    rig.at(0, power_test::kBeforeWrapMs);
    rig.at(0, power_test::kBeforeWrapMs + kExpectedDebounceMs);
    EXPECT_EQ(rig.alert.state(), AlertState::Active);
}
