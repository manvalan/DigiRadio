// uses-cert: stamp-file GOLD 6E30-768C-C509-0276
/// @file
/// Host tests of the order in which the maintenance link is set up and taken
/// down.

#include <algorithm>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "ble_shell/protocomm_link.hpp"
#include "fake_protocomm_api.hpp"
#include "protocomm_link_fixture.hpp"

namespace {

using ble_maint::AdvertisingMode;
using ble_maint::TransportError;
using ble_shell_test::LinkFixture;

/// The calls of a start that works.
const std::vector<std::string> kStartCalls{
    "create",
    "register",
    "startBle",
    "setVersion",
    "setSecurity",
    "addEndpoint.status",
    "addEndpoint.wifi-set",
    "addEndpoint.safe-restart",
    "addEndpoint.bt-status",
    "addEndpoint.bt-pair"};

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

/// Without the event loop the handler is refused: the BLE is never started
/// and the reason says why.
// uses-cert: stamp GOLD 86D3-B0C9-25D5-DD36
TEST_F(LinkFixture, WithoutTheEventLoopTheBleIsNeverStarted)
{
    log_.refused.insert("register");

    const auto started = link_.start(record());

    ASSERT_FALSE(started.has_value());
    EXPECT_EQ(started.error(), TransportError::NoEventLoop);
    EXPECT_EQ(log_.calls,
              (std::vector<std::string>{"create", "register", "destroy"}));
}

/// A start of the BLE that is refused leaves nothing running to stop.
// uses-cert: stamp GOLD 017C-182A-39C1-4781
TEST_F(LinkFixture, ARefusedBleStartReleasesWithoutStopping)
{
    log_.refused.insert("startBle");

    const auto started = link_.start(record());

    ASSERT_FALSE(started.has_value());
    EXPECT_EQ(started.error(), TransportError::StartFailed);
    EXPECT_EQ(log_.calls, (std::vector<std::string>{
                              "create", "register", "startBle", "unregister",
                              "destroy"}));
}

/// A step that fails after the BLE started does not stop it there and then.
// uses-cert: stamp GOLD 4B0D-5281-174E-AF47
TEST_F(LinkFixture, AFailedStepDoesNotStopBeforeTheHostSynced)
{
    log_.refused.insert("setSecurity");

    EXPECT_FALSE(link_.start(record()).has_value());
    EXPECT_FALSE(link_.start(record()).has_value());
    const auto off = advertise(AdvertisingMode::Off);
    link_.stop();

    ASSERT_FALSE(off.has_value());
    EXPECT_EQ(off.error(), TransportError::NotReady);
    EXPECT_EQ(log_.countOf("create"), 1);
    EXPECT_EQ(log_.countOf("stopBle"), 0);
}

/// Once the host has synchronised the next call takes the stack down, and a
/// new start follows.
// uses-cert: stamp GOLD 4618-AF36-E130-9EB8
TEST_F(LinkFixture, AFailedStackIsStoppedOnceTheHostSynced)
{
    log_.refused.insert("setSecurity");
    EXPECT_FALSE(link_.start(record()).has_value());
    log_.refused.clear();
    log_.synced = true;
    log_.calls.clear();

    ASSERT_TRUE(link_.start(record()).has_value());

    ASSERT_GT(log_.calls.size(), kStopCalls.size());
    EXPECT_TRUE(std::equal(kStopCalls.begin(), kStopCalls.end(),
                           log_.calls.begin()));
    EXPECT_EQ(log_.countOf("create"), 1);
}

/// A stack that did not come up does not pass for one that advertises.
// uses-cert: stamp GOLD A7E2-126C-3514-6CEE
TEST_F(LinkFixture, AFailedStackDoesNotAdvertise)
{
    log_.refused.insert("setSecurity");
    EXPECT_FALSE(link_.start(record()).has_value());

    EXPECT_FALSE(advertise(AdvertisingMode::Fast).has_value());
}

/// A healthy stack is not stopped before the host synchronised either.
// uses-cert: stamp GOLD F88C-E85E-4C56-692A
TEST_F(LinkFixture, OffRightAfterTheStartWaitsForTheHost)
{
    ASSERT_TRUE(link_.start(record()).has_value());

    const auto off = advertise(AdvertisingMode::Off);

    ASSERT_FALSE(off.has_value());
    EXPECT_EQ(off.error(), TransportError::NotReady);
    EXPECT_EQ(log_.countOf("stopBle"), 0);
    log_.synced = true;
    EXPECT_TRUE(advertise(AdvertisingMode::Off).has_value());
    EXPECT_EQ(log_.countOf("stopBle"), 1);
}

/// A stopped stack ends the session that ran on it: the window does not stay
/// open for a session that can no longer exist.
// uses-cert: stamp GOLD 17F6-2533-29F0-BEE1
TEST_F(LinkFixture, AStoppedStackEndsTheSession)
{
    ASSERT_TRUE(link_.start(record()).has_value());
    gate_.succeeded();
    log_.synced = true;

    ASSERT_TRUE(advertise(AdvertisingMode::Off).has_value());

    EXPECT_EQ(gate_.session(), ble_maint::SessionState::None);
}

/// A stack that cannot be stopped yet keeps its session.
// uses-cert: stamp GOLD 9288-F426-7A9C-0C1E
TEST_F(LinkFixture, AStackNotStoppedKeepsTheSession)
{
    ASSERT_TRUE(link_.start(record()).has_value());
    gate_.succeeded();

    static_cast<void>(advertise(AdvertisingMode::Off));

    EXPECT_EQ(gate_.session(), ble_maint::SessionState::Active);
}
