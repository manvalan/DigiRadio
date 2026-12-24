// uses-cert: stamp-file GOLD 7BAD-7D54-A7C7-84A4
/// @file
/// Host tests of RSTB with the boot mode line.

#include <gtest/gtest.h>

#include "../platform_core/fake_gpio_pin.hpp"
#include "radio/boot_constants.hpp"
#include "radio/smode_reset_pin.hpp"

namespace {

using platform_test::FakeGpioPin;

// uses-cert: stamp GOLD 184C-2DEF-551C-4B84
struct Lines {
    FakeGpioPin rstb;
    FakeGpioPin smode;
    radio::SmodeResetPin pin{rstb, smode};
};

}  // namespace

/// Releasing the reset finds SMODE already driven for SPI.
// uses-cert: stamp GOLD 609F-E059-8AD8-2EE0
TEST(SmodeResetPin, ReleaseSelectsSpiFirst)
{
    Lines lines;
    ASSERT_TRUE(lines.pin.setOutput(radio::kRstbReleased).has_value());
    EXPECT_EQ(lines.smode.state(), FakeGpioPin::PinState::Output);
    EXPECT_EQ(lines.smode.outputLevel(), radio::kSmodeSpi);
    EXPECT_EQ(lines.rstb.outputLevel(), radio::kRstbReleased);
}

/// Holding the chip in reset drives RSTB alone.
// uses-cert: stamp GOLD 460F-F344-0D31-609C
TEST(SmodeResetPin, AssertLeavesSmodeAlone)
{
    Lines lines;
    ASSERT_TRUE(lines.pin.setOutput(radio::kRstbAsserted).has_value());
    EXPECT_TRUE(lines.smode.calls().empty());
}

/// Without SMODE the reset is not released.
// uses-cert: stamp GOLD F891-9C6C-9853-1F8F
TEST(SmodeResetPin, NoReleaseWithoutSmode)
{
    Lines lines;
    lines.smode.failNext(platform::PlatformError::Driver);
    EXPECT_FALSE(lines.pin.setOutput(radio::kRstbReleased).has_value());
    EXPECT_TRUE(lines.rstb.calls().empty());
}

/// Reading and releasing go to RSTB.
// uses-cert: stamp GOLD A843-E6E9-1394-2E9F
TEST(SmodeResetPin, ReadAndReleaseAreRstb)
{
    Lines lines;
    lines.rstb.setInputLevel(radio::kRstbReleased);
    EXPECT_EQ(lines.pin.readLevel(), radio::kRstbReleased);
    ASSERT_TRUE(lines.pin.releaseToHighZ().has_value());
    EXPECT_TRUE(lines.smode.calls().empty());
}
