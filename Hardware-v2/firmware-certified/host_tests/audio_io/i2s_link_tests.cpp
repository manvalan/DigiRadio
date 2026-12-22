// uses-cert: stamp-file GOLD 961E-090D-2404-8355
/// @file
/// Host tests of the I2S link state machine.

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "aio/i2s_link.hpp"
#include "i2s_link_rig.hpp"

namespace {

using aio::I2sError;
using aio::I2sLinkState;
using aio_test::LinkRig;
using Calls = std::vector<std::string>;
using platform_test::FakeGpioPin;

/// Name that a pin logs when it is released.
constexpr char kReleased[] = "releaseToHighZ";

/// Expects the same calls on each of the four pins.
// uses-cert: stamp GOLD 46F7-1A0D-F28D-ECB7
void expectPinCalls(const LinkRig& rig, const Calls& expected)
{
    for (const FakeGpioPin* pin : {&rig.bclk, &rig.ws, &rig.dout, &rig.din}) {
        EXPECT_EQ(pin->calls(), expected);
    }
}

}  // namespace

// uses-cert: stamp GOLD 713D-DC32-5638-2D4F
TEST(I2sLink, StartsParkedAndTouchesNothing)
{
    const LinkRig rig;
    EXPECT_EQ(rig.link.state(), I2sLinkState::Parked);
    EXPECT_TRUE(rig.api.calls.empty());
}

// uses-cert: stamp GOLD 88B6-DF02-E15B-71B0
TEST(I2sLink, StartOpensTheChannelWithTheConfiguration)
{
    LinkRig rig;
    EXPECT_TRUE(rig.link.start().has_value());
    EXPECT_EQ(rig.link.state(), I2sLinkState::Open);
    EXPECT_EQ(rig.api.calls, Calls{"open"});
    EXPECT_EQ(rig.api.opened, aio::I2sLinkConfig::forBoard());
}

// uses-cert: stamp GOLD 0160-6026-CABE-0E49
TEST(I2sLink, StartWithTheOptionOffParksThePinsAndOpensNothing)
{
    LinkRig rig;
    rig.conditions.option = false;
    const auto started = rig.link.start();
    ASSERT_FALSE(started.has_value());
    EXPECT_EQ(started.error(), I2sError::Disabled);
    EXPECT_EQ(rig.link.state(), I2sLinkState::Disabled);
    EXPECT_TRUE(rig.api.calls.empty());
    expectPinCalls(rig, {kReleased});
}

// uses-cert: stamp GOLD 9D8D-1EE9-1C3C-11EF
TEST(I2sLink, OptionTurnedOffClosesAnOpenChannel)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    rig.conditions.option = false;
    EXPECT_FALSE(rig.link.start().has_value());
    EXPECT_EQ(rig.api.calls, (Calls{"open", "close"}));
    EXPECT_EQ(rig.link.state(), I2sLinkState::Disabled);
}

// uses-cert: stamp GOLD B122-374B-1503-6CDB
TEST(I2sLink, APinThatDoesNotFloatIsReportedAndTheOthersStillDo)
{
    LinkRig rig;
    rig.conditions.option = false;
    rig.bclk.failNext(platform::PlatformError::Driver);
    const auto started = rig.link.start();
    ASSERT_FALSE(started.has_value());
    EXPECT_EQ(started.error(), I2sError::IoFailed);
    expectPinCalls(rig, {kReleased});
}

// uses-cert: stamp GOLD 016A-61F0-F8ED-4D70
TEST(I2sLink, StartWithoutARunningDspTouchesNothing)
{
    LinkRig rig;
    rig.conditions.running = false;
    const auto started = rig.link.start();
    ASSERT_FALSE(started.has_value());
    EXPECT_EQ(started.error(), I2sError::NotReady);
    EXPECT_EQ(rig.link.state(), I2sLinkState::Parked);
    EXPECT_TRUE(rig.api.calls.empty());
    expectPinCalls(rig, {});
}

// uses-cert: stamp GOLD 2A16-AC6F-408D-2E3B
TEST(I2sLink, StartTwiceOpensOnce)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    EXPECT_TRUE(rig.link.start().has_value());
    EXPECT_EQ(rig.api.calls, Calls{"open"});
}

// uses-cert: stamp GOLD 84BE-DB2D-23B5-312B
TEST(I2sLink, AFailedOpenParksThePins)
{
    LinkRig rig;
    rig.api.failure = I2sError::IoFailed;
    const auto started = rig.link.start();
    ASSERT_FALSE(started.has_value());
    EXPECT_EQ(started.error(), I2sError::OpenFailed);
    EXPECT_EQ(rig.link.state(), I2sLinkState::Parked);
    expectPinCalls(rig, {kReleased});
}

// uses-cert: stamp GOLD 3C3C-1326-0940-551D
TEST(I2sLink, StopClosesTheChannelBeforeParkingThePins)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    rig.api.onClose = [&rig] { expectPinCalls(rig, {}); };
    EXPECT_TRUE(rig.link.stop().has_value());
    EXPECT_EQ(rig.api.calls, (Calls{"open", "close"}));
    EXPECT_EQ(rig.link.state(), I2sLinkState::Parked);
    expectPinCalls(rig, {kReleased});
}

// uses-cert: stamp GOLD EB33-1FFC-18A9-05C4
TEST(I2sLink, StopWithoutAChannelOnlyParksThePins)
{
    LinkRig rig;
    EXPECT_TRUE(rig.link.stop().has_value());
    EXPECT_TRUE(rig.api.calls.empty());
    expectPinCalls(rig, {kReleased});
}

// uses-cert: stamp GOLD 4376-285C-B478-86FB
TEST(I2sLink, StopReportsAPinThatDoesNotFloat)
{
    LinkRig rig;
    rig.din.failNext(platform::PlatformError::Driver);
    const auto stopped = rig.link.stop();
    ASSERT_FALSE(stopped.has_value());
    EXPECT_EQ(stopped.error(), I2sError::IoFailed);
}

// uses-cert: stamp GOLD D6F4-0080-42B6-96F6
TEST(I2sLink, APowerCycleOfTheAnalogSectionReopensTheChannel)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    rig.conditions.running = false;
    rig.conditions.epoch = rig.conditions.epoch.next();
    rig.conditions.running = true;
    rig.api.onClose = [&rig] { expectPinCalls(rig, {}); };
    EXPECT_TRUE(rig.link.start().has_value());
    EXPECT_EQ(rig.api.calls, (Calls{"open", "close", "open"}));
    EXPECT_EQ(rig.link.state(), I2sLinkState::Open);
    expectPinCalls(rig, {kReleased});
}

// uses-cert: stamp GOLD CBAC-B61E-8B9D-7B26
TEST(I2sLink, AStartWithTheAnalogSectionOffLeavesTheLinkNotOpen)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    rig.conditions.running = false;
    const auto started = rig.link.start();
    ASSERT_FALSE(started.has_value());
    EXPECT_EQ(started.error(), I2sError::NotReady);
    EXPECT_EQ(rig.link.state(), I2sLinkState::Parked);
    EXPECT_EQ(rig.api.calls, (Calls{"open", "close"}));
    expectPinCalls(rig, {kReleased});
    rig.conditions.epoch = rig.conditions.epoch.next();
    rig.conditions.running = true;
    EXPECT_TRUE(rig.link.start().has_value());
    EXPECT_EQ(rig.api.calls, (Calls{"open", "close", "open"}));
}

// uses-cert: stamp GOLD EDA7-9C18-62A7-A705
TEST(I2sLink, StartInTheSamePowerUpDoesNotReopen)
{
    LinkRig rig;
    rig.conditions.epoch = rig.conditions.epoch.next();
    ASSERT_TRUE(rig.link.start().has_value());
    EXPECT_TRUE(rig.link.start().has_value());
    EXPECT_EQ(rig.api.calls, Calls{"open"});
    expectPinCalls(rig, {});
}

// uses-cert: stamp GOLD C62B-9BF1-5BEF-0084
TEST(I2sLink, AfterAPowerCycleTheOptionOffStillDisables)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    rig.conditions.epoch = rig.conditions.epoch.next();
    rig.conditions.option = false;
    const auto started = rig.link.start();
    ASSERT_FALSE(started.has_value());
    EXPECT_EQ(started.error(), I2sError::Disabled);
    EXPECT_EQ(rig.link.state(), I2sLinkState::Disabled);
    EXPECT_EQ(rig.api.calls, (Calls{"open", "close"}));
}

// uses-cert: stamp GOLD CE50-75BA-EF9E-9BC7
TEST(I2sLink, AStaleChannelWhosePinsDoNotFloatIsReportedNotReopened)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    rig.conditions.epoch = rig.conditions.epoch.next();
    rig.ws.failNext(platform::PlatformError::Driver);
    const auto started = rig.link.start();
    ASSERT_FALSE(started.has_value());
    EXPECT_EQ(started.error(), I2sError::IoFailed);
    EXPECT_EQ(rig.link.state(), I2sLinkState::Parked);
    EXPECT_EQ(rig.api.calls, (Calls{"open", "close"}));
}
