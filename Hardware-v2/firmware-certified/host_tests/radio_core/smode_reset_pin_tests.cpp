// uses-cert: stamp-file GOLD 08B7-7E00-648F-55BE
/// @file
/// Host tests of RSTB with the boot mode line.

#include <gtest/gtest.h>

#include "../platform_core/fake_gpio_pin.hpp"
#include "radio/boot_constants.hpp"
#include "radio/smode_reset_pin.hpp"

namespace {

using platform_test::FakeGpioPin;

// uses-cert: stamp GOLD 5E3B-FC56-D321-71DE
struct Lines {
    FakeGpioPin rstb;
    FakeGpioPin smode;
    radio::SmodeResetPin pin{rstb, smode};
};

}  // namespace

/// Releasing the reset finds SMODE already driven for SPI.
// uses-cert: stamp GOLD 648B-6AF7-1AA2-0BC0
TEST(SmodeResetPin, ReleaseSelectsSpiFirst)
{
    Lines lines;
    ASSERT_TRUE(lines.pin.setOutput(radio::kRstbReleased).has_value());
    EXPECT_EQ(lines.smode.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(lines.smode.outputLevel(), radio::kSmodeSpi);
    EXPECT_EQ(lines.rstb.outputLevel(), radio::kRstbReleased);
}

/// Holding the chip in reset drives RSTB alone.
// uses-cert: stamp GOLD 2AA1-1463-B50D-1C93
TEST(SmodeResetPin, AssertLeavesSmodeAlone)
{
    Lines lines;
    ASSERT_TRUE(lines.pin.setOutput(radio::kRstbAsserted).has_value());
    EXPECT_TRUE(lines.smode.calls().empty());
}

/// Without SMODE the reset is not released.
// uses-cert: stamp GOLD 2BB2-6262-9706-E098
TEST(SmodeResetPin, NoReleaseWithoutSmode)
{
    Lines lines;
    lines.smode.failNext(platform::PlatformError::Driver);
    EXPECT_FALSE(lines.pin.setOutput(radio::kRstbReleased).has_value());
    EXPECT_TRUE(lines.rstb.calls().empty());
}

/// Reading and releasing go to RSTB.
// uses-cert: stamp GOLD 2682-FB45-70C1-4DC0
TEST(SmodeResetPin, ReadAndReleaseAreRstb)
{
    Lines lines;
    lines.rstb.setInputLevel(radio::kRstbReleased);
    EXPECT_EQ(lines.pin.readLevel(), radio::kRstbReleased);
    ASSERT_TRUE(lines.pin.releaseToHighZ().has_value());
    EXPECT_TRUE(lines.smode.calls().empty());
}
