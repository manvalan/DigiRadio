// uses-cert: stamp-file GOLD 9A3D-D587-97F0-9B8E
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
// uses-cert: stamp GOLD A15A-0860-D281-9FB2
PlatformError errorOf(platform::SharedSpiDevice& device)
{
    const std::array<std::uint8_t, 1> frame{};
    return device.transfer(frame, {}).error();
}

}  // namespace

/// The first frame sets the host up with both devices.
// uses-cert: stamp GOLD B6FE-49C1-C4A5-5E21
TEST(SharedSpiBus, OpensWithBothDevicesAtTheFirstFrame)
{
    SharedSpiRig rig;
    EXPECT_TRUE(rig.api.calls.empty());
    EXPECT_TRUE(rig.send(rig.tuner));
    EXPECT_EQ(rig.api.calls, kOpening);
    EXPECT_EQ(rig.api.devices.size(), 2);
}

/// Each device reaches its own chip select and gets the reply.
// uses-cert: stamp GOLD 1CAA-B8FE-CAB3-A36C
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
// uses-cert: stamp GOLD E7A1-3D98-24C8-CA5C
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
// uses-cert: stamp GOLD 5AFC-53AD-024A-8DE9
TEST(SharedSpiBus, KeepsTheHostWithinAPowerOn)
{
    SharedSpiRig rig;
    EXPECT_TRUE(rig.send(rig.tuner));
    EXPECT_TRUE(rig.send(rig.dsp));
    EXPECT_TRUE(rig.send(rig.tuner));
    EXPECT_EQ(rig.api.calls, kOpening);
}

/// With the supply off the driver is not called, before or after opening.
// uses-cert: stamp GOLD 3D90-A5DB-7149-8955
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
// uses-cert: stamp GOLD 0354-43B4-D662-C7AF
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
// uses-cert: stamp GOLD FF79-627A-6161-EBA4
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
// uses-cert: stamp GOLD 60FC-AD2C-A3A7-3B4D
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
// uses-cert: stamp GOLD C43E-62D0-06EF-5000
TEST(SharedSpiBus, SizesTheHostForTheLongestFrame)
{
    SharedSpiRig rig;
    EXPECT_TRUE(rig.send(rig.tuner));
    ASSERT_TRUE(rig.api.lastSetup.has_value());
    EXPECT_EQ(rig.api.lastSetup->maxTransfer,
              platform::byteCount(platform_test::kLongFrame));
    EXPECT_EQ(rig.api.lastSetup->pins.sclk, platform::kPinSpiSclk);
}
