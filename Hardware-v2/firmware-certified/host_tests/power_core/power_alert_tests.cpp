// uses-cert: stamp-file GOLD 502D-D21D-C1A9-A209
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
// uses-cert: stamp GOLD CE9C-E4A9-1F55-EA4D
struct AlertRig {
    // uses-cert: stamp GOLD DEE5-8B66-3693-2963
    AlertRig() { pin.setInputLevel(core::PinLevel::High); }

    /// Samples with the line at the level.
    // uses-cert: stamp GOLD C1A2-D1A0-EAB8-C229
    void at(core::PinLevel level, std::uint32_t nowMs)
    {
        pin.setInputLevel(level);
        alert.sample(nowMs);
    }

    FakeGpioPin pin;
    power::PowerAlert alert{pin};
};

}  // namespace

// uses-cert: stamp GOLD 9857-B24F-F74E-F063
TEST(PowerAlert, UsesTheDebounceTime)
{
    EXPECT_EQ(power::kAlertDebounce.value(), kExpectedDebounceMs);
}

// uses-cert: stamp GOLD FC59-3FE0-0BDE-AFAA
TEST(PowerAlert, IsUnknownBeforeTheFirstSample)
{
    AlertRig rig;
    EXPECT_EQ(rig.alert.state(), AlertState::Unknown);
    EXPECT_FALSE(rig.alert.active());
}

// uses-cert: stamp GOLD ECD1-9171-A579-E73D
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

// uses-cert: stamp GOLD 4A64-0707-CC37-AD42
TEST(PowerAlert, IsActiveAfterAStableLow)
{
    AlertRig rig;
    rig.at(kHigh, kStartMs);
    rig.at(kLow, kStartMs);
    rig.at(kLow, kStartMs + kExpectedDebounceMs);
    EXPECT_EQ(rig.alert.state(), AlertState::Active);
    EXPECT_TRUE(rig.alert.active());
}

// uses-cert: stamp GOLD 63C4-96EF-5C89-7863
TEST(PowerAlert, StaysUnknownWhileTheFirstLowIsNotStable)
{
    AlertRig rig;
    rig.at(kLow, kStartMs);
    EXPECT_EQ(rig.alert.state(), AlertState::Unknown);
}

// uses-cert: stamp GOLD CF1D-58FE-5D1F-FAF2
TEST(PowerAlert, GoesIdleWhenTheLineIsBackHigh)
{
    AlertRig rig;
    rig.at(kLow, kStartMs);
    rig.at(kLow, kStartMs + kExpectedDebounceMs);
    rig.at(kHigh, kStartMs + kExpectedDebounceMs + 1);
    EXPECT_EQ(rig.alert.state(), AlertState::Idle);
}

// uses-cert: stamp GOLD 4742-6C29-5236-3759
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

// uses-cert: stamp GOLD 9FBA-D227-97C0-39D5
TEST(PowerAlert, MeasuresTheTimeAcrossAClockWrap)
{
    AlertRig rig;
    rig.at(kLow, power_test::kBeforeWrapMs);
    rig.at(kLow, power_test::kBeforeWrapMs + kExpectedDebounceMs);
    EXPECT_EQ(rig.alert.state(), AlertState::Active);
}
