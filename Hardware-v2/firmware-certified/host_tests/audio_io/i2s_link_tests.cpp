// uses-cert: stamp-file GOLD 4035-6C5A-67A2-8656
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
// uses-cert: stamp GOLD EECD-8D24-DF75-E2DB
void expectPinCalls(const LinkRig& rig, const Calls& expected)
{
    for (const FakeGpioPin* pin : {&rig.bclk, &rig.ws, &rig.dout, &rig.din}) {
        EXPECT_EQ(pin->calls(), expected);
    }
}

}  // namespace

// uses-cert: stamp GOLD 102D-8DBE-F68E-7951
TEST(I2sLink, StartsParkedAndTouchesNothing)
{
    const LinkRig rig;
    EXPECT_EQ(rig.link.state(), I2sLinkState::Parked);
    EXPECT_TRUE(rig.api.calls.empty());
}

// uses-cert: stamp GOLD 2672-3144-ADC0-91B2
TEST(I2sLink, StartOpensTheChannelWithTheConfiguration)
{
    LinkRig rig;
    EXPECT_TRUE(rig.link.start().has_value());
    EXPECT_EQ(rig.link.state(), I2sLinkState::Open);
    EXPECT_EQ(rig.api.calls, Calls{"open"});
    EXPECT_EQ(rig.api.opened, aio::I2sLinkConfig::forBoard());
}

// uses-cert: stamp GOLD F8F9-4067-6E6F-0203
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

// uses-cert: stamp GOLD 377F-6951-101B-745D
TEST(I2sLink, OptionTurnedOffClosesAnOpenChannel)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    rig.conditions.option = false;
    EXPECT_FALSE(rig.link.start().has_value());
    EXPECT_EQ(rig.api.calls, (Calls{"open", "close"}));
    EXPECT_EQ(rig.link.state(), I2sLinkState::Disabled);
}

// uses-cert: stamp GOLD 79F1-A0E8-C752-211A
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

// uses-cert: stamp GOLD FD50-FAE6-B8BE-B0E6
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

// uses-cert: stamp GOLD A150-E137-AABD-91F5
TEST(I2sLink, StartTwiceOpensOnce)
{
    LinkRig rig;
    ASSERT_TRUE(rig.link.start().has_value());
    EXPECT_TRUE(rig.link.start().has_value());
    EXPECT_EQ(rig.api.calls, Calls{"open"});
}

// uses-cert: stamp GOLD BFB4-053E-8EE3-678F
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

// uses-cert: stamp GOLD 4D52-F83B-881B-3153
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

// uses-cert: stamp GOLD 60FA-E140-9656-464F
TEST(I2sLink, StopWithoutAChannelOnlyParksThePins)
{
    LinkRig rig;
    EXPECT_TRUE(rig.link.stop().has_value());
    EXPECT_TRUE(rig.api.calls.empty());
    expectPinCalls(rig, {kReleased});
}

// uses-cert: stamp GOLD 0710-9003-FBDE-3450
TEST(I2sLink, StopReportsAPinThatDoesNotFloat)
{
    LinkRig rig;
    rig.din.failNext(platform::PlatformError::Driver);
    const auto stopped = rig.link.stop();
    ASSERT_FALSE(stopped.has_value());
    EXPECT_EQ(stopped.error(), I2sError::IoFailed);
}

// uses-cert: stamp GOLD 233D-15F1-DF8D-8DBC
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

// uses-cert: stamp GOLD 39EB-1873-2276-D564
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

// uses-cert: stamp GOLD 6F88-658B-6888-67BA
TEST(I2sLink, StartInTheSamePowerUpDoesNotReopen)
{
    LinkRig rig;
    rig.conditions.epoch = rig.conditions.epoch.next();
    ASSERT_TRUE(rig.link.start().has_value());
    EXPECT_TRUE(rig.link.start().has_value());
    EXPECT_EQ(rig.api.calls, Calls{"open"});
    expectPinCalls(rig, {});
}

// uses-cert: stamp GOLD 7668-BD80-D1B4-4271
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

// uses-cert: stamp GOLD D8F9-F137-9719-C5B8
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
