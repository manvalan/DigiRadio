// uses-cert: stamp-file GOLD 0DFC-5F89-106A-9F0E
/// @file
/// Host tests of the single owner of the shared SPI host.

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "shared_spi_rig.hpp"

namespace {

using platform::PlatformError;
using platform_test::SharedSpiRig;

const std::string kAddTuner =
    "add " + std::to_string(platform::kPinSi4684Cs.value());
const std::string kAddDsp =
    "add " + std::to_string(platform::kPinAdauCs.value());
const std::vector<std::string> kOpening{"init", kAddTuner, kAddDsp};
const std::vector<std::string> kReopening{
    "init", kAddTuner, kAddDsp, "remove", "remove",
    "free", "init",    kAddTuner, kAddDsp};

/// The error of one byte sent to a device.
// uses-cert: stamp GOLD ED36-332C-95BC-5342
PlatformError errorOf(platform::SharedSpiDevice& device)
{
    const std::array<std::uint8_t, 1> frame{};
    return device.transfer(frame, {}).error();
}

}  // namespace

/// The first frame sets the host up with both devices.
// uses-cert: stamp GOLD A05B-C0E6-A192-1DD3
TEST(SharedSpiBus, OpensWithBothDevicesAtTheFirstFrame)
{
    SharedSpiRig rig;
    EXPECT_TRUE(rig.api.calls.empty());
    EXPECT_TRUE(rig.send(rig.tuner));
    EXPECT_EQ(rig.api.calls, kOpening);
    EXPECT_EQ(rig.api.devices.size(), 2);
}

/// Each device reaches its own chip select and gets the reply.
// uses-cert: stamp GOLD 9640-8CE5-77ED-9EF8
TEST(SharedSpiBus, EachDeviceMovesItsOwnFrames)
{
    SharedSpiRig rig;
    std::array<std::uint8_t, 2> reply{};
    const auto received = rig.dsp.transfer(reply, reply);
    ASSERT_TRUE(received.has_value());
    EXPECT_EQ(*received, platform::byteCount(reply.size()));
    EXPECT_TRUE(rig.send(rig.tuner));
    EXPECT_EQ(rig.api.frames,
              (std::vector<std::uint8_t>{platform::kPinAdauCs.value(),
                                         platform::kPinSi4684Cs.value()}));
}

/// A new power-on takes everything down and sets it up once.
// uses-cert: stamp GOLD EAC4-EA87-D8C6-74CD
TEST(SharedSpiBus, ReopensOnceAfterANewPowerOn)
{
    SharedSpiRig rig;
    EXPECT_TRUE(rig.send(rig.tuner));
    rig.power.on = false;
    EXPECT_EQ(errorOf(rig.dsp), PlatformError::NotPowered);
    rig.power.powerCycle();
    rig.power.on = true;
    EXPECT_TRUE(rig.send(rig.dsp));
    EXPECT_TRUE(rig.send(rig.tuner));
    EXPECT_EQ(rig.api.calls, kReopening);
}

/// Within one power-on the host is set up once.
// uses-cert: stamp GOLD 1246-2C5D-7A4C-D349
TEST(SharedSpiBus, KeepsTheHostWithinAPowerOn)
{
    SharedSpiRig rig;
    EXPECT_TRUE(rig.send(rig.tuner));
    EXPECT_TRUE(rig.send(rig.dsp));
    EXPECT_TRUE(rig.send(rig.tuner));
    EXPECT_EQ(rig.api.calls, kOpening);
}

/// With the supply off the driver is not called, before or after opening.
// uses-cert: stamp GOLD 852C-22B5-A22F-A78D
TEST(SharedSpiBus, TouchesNothingWhileOff)
{
    SharedSpiRig rig;
    rig.power.on = false;
    EXPECT_EQ(errorOf(rig.tuner), PlatformError::NotPowered);
    EXPECT_TRUE(rig.api.calls.empty());
    rig.power.on = true;
    EXPECT_TRUE(rig.send(rig.tuner));
    rig.power.on = false;
    rig.power.powerCycle();
    EXPECT_EQ(errorOf(rig.tuner), PlatformError::NotPowered);
    EXPECT_EQ(rig.api.calls, kOpening);
    EXPECT_EQ(rig.api.frames.size(), 1);
}

/// A host that cannot be set up moves no byte and is tried again.
// uses-cert: stamp GOLD 4284-501C-FB5F-E9AE
TEST(SharedSpiBus, RetriesAFailedInitialization)
{
    SharedSpiRig rig;
    rig.api.failing = "init";
    EXPECT_EQ(errorOf(rig.tuner), PlatformError::Driver);
    EXPECT_TRUE(rig.api.frames.empty());
    rig.api.failing.reset();
    EXPECT_TRUE(rig.send(rig.tuner));
}

/// What a failed opening left is removed before the next one.
// uses-cert: stamp GOLD AB64-274C-94D1-7ABB
TEST(SharedSpiBus, ClearsAHalfOpenedHostBeforeRetrying)
{
    SharedSpiRig rig;
    rig.api.failing = kAddDsp;
    EXPECT_FALSE(rig.send(rig.tuner));
    EXPECT_TRUE(rig.api.frames.empty());
    rig.api.failing.reset();
    EXPECT_TRUE(rig.send(rig.dsp));
    EXPECT_EQ(rig.api.count("remove"), 1);
    EXPECT_EQ(rig.api.count("free"), 1);
    EXPECT_EQ(rig.api.devices.size(), 2);
}

/// A removal or a release that fails is tried again, and nothing is moved
/// meanwhile.
// uses-cert: stamp GOLD 4A33-9ED9-52F4-522B
TEST(SharedSpiBus, RetriesAFailedTakingDown)
{
    for (const std::string step : {"remove", "free"}) {
        SharedSpiRig rig;
        EXPECT_TRUE(rig.send(rig.tuner));
        rig.power.powerCycle();
        rig.api.failing = step;
        EXPECT_FALSE(rig.send(rig.tuner)) << step;
        EXPECT_EQ(rig.api.count("init"), 1) << step;
        rig.api.failing.reset();
        EXPECT_TRUE(rig.send(rig.tuner)) << step;
        EXPECT_EQ(rig.api.count("init"), 2) << step;
    }
}

/// The host is sized for the longest frame of any device.
// uses-cert: stamp GOLD 7E45-D4BB-FF2C-02CE
TEST(SharedSpiBus, SizesTheHostForTheLongestFrame)
{
    SharedSpiRig rig;
    EXPECT_TRUE(rig.send(rig.tuner));
    ASSERT_TRUE(rig.api.lastSetup.has_value());
    EXPECT_EQ(rig.api.lastSetup->maxTransfer,
              platform::byteCount(platform_test::kLongFrame));
    EXPECT_EQ(rig.api.lastSetup->pins.sclk, platform::kPinSpiSclk);
}
