// uses-cert: stamp-file GOLD 9304-1FFA-67F1-E607
/// @file
/// Host tests of the order in which the maintenance link is set up and taken
/// down.

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "ble_shell/protocomm_link.hpp"
#include "fake_protocomm_api.hpp"
#include "protocomm_link_fixture.hpp"

namespace {

using ble_maint::AdvertisingMode;
using ble_shell_test::LinkFixture;

/// The calls of a start that works.
const std::vector<std::string> kStartCalls{
    "create",
    "startBle",
    "setVersion",
    "setSecurity",
    "addEndpoint.status",
    "addEndpoint.wifi-set",
    "addEndpoint.safe-restart",
    "addEndpoint.bt-status",
    "addEndpoint.bt-pair",
    "register"};

/// The calls of a stop.
const std::vector<std::string> kStopCalls{"unregister", "stopBle", "destroy"};

}  // namespace

/// The order of a start.
// uses-cert: stamp GOLD BC6B-E665-BBF1-B12D
TEST_F(LinkFixture, StartSetsUpInOrder)
{
    ASSERT_TRUE(link_.start(record()).has_value());

    EXPECT_EQ(log_.calls, kStartCalls);
}

/// Advertising Off takes the stack down.
// uses-cert: stamp GOLD 2C31-4A83-AABA-3D7C
TEST_F(LinkFixture, OffStopsTheStack)
{
    ASSERT_TRUE(link_.start(record()).has_value());
    log_.calls.clear();
    log_.synced = true;

    ASSERT_TRUE(advertise(AdvertisingMode::Off).has_value());

    EXPECT_EQ(log_.calls, kStopCalls);
    EXPECT_TRUE(link_.stoppedCleanly());
}

/// A stop of a stack that is down asks for nothing.
// uses-cert: stamp GOLD B019-8F23-54C2-9ED8
TEST_F(LinkFixture, StopWithoutAStackAsksForNothing)
{
    link_.stop();

    EXPECT_TRUE(log_.calls.empty());
}

/// Advertising again after Off starts the stack with the kept record.
// uses-cert: stamp GOLD 3BB4-8177-0098-50EA
TEST_F(LinkFixture, AdvertisingAfterOffStartsAgain)
{
    ASSERT_TRUE(link_.start(record()).has_value());
    log_.synced = true;
    ASSERT_TRUE(advertise(AdvertisingMode::Off).has_value());
    log_.calls.clear();

    ASSERT_TRUE(advertise(AdvertisingMode::Fast).has_value());

    EXPECT_EQ(log_.calls, kStartCalls);
}

/// An instance that cannot be created fails the start and nothing follows.
// uses-cert: stamp GOLD 3197-1A14-06F0-3E17
TEST_F(LinkFixture, NoInstanceNoStart)
{
    log_.refused.insert("create");

    EXPECT_FALSE(link_.start(record()).has_value());

    EXPECT_EQ(log_.calls, (std::vector<std::string>{"create"}));
}

/// A stop that ESP-IDF refuses is remembered.
// uses-cert: stamp GOLD 9819-01CC-54D7-166F
TEST_F(LinkFixture, ARefusedStopIsNotClean)
{
    ASSERT_TRUE(link_.start(record()).has_value());
    log_.synced = true;
    log_.refused.insert("stopBle");

    link_.stop();

    EXPECT_FALSE(link_.stoppedCleanly());
}

/// A step that fails after the start fails the start, and the stack is taken
/// down there and then.
// uses-cert: stamp GOLD BBCA-7EC0-22B4-3C37
TEST_F(LinkFixture, AFailedStepFailsTheStartAndStops)
{
    log_.refused.insert("setSecurity");

    EXPECT_FALSE(link_.start(record()).has_value());

    EXPECT_EQ(log_.calls, (std::vector<std::string>{
                              "create", "startBle", "setVersion",
                              "setSecurity", "unregister", "stopBle",
                              "destroy"}));
}
