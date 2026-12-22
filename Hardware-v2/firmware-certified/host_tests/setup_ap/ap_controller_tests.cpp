// uses-cert: stamp-file GOLD 6354-1AB8-2AB4-505F
/// @file
/// The access point opened and closed by the Wi-Fi task.

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "controller_rig.hpp"

namespace {

using setup_ap::ApFault;
using setup_ap::ApState;
using namespace setup_ap_test;
using Calls = std::vector<std::string>;

constexpr char kStarted[] = "start DigiRadio-CC4D";

// uses-cert: stamp GOLD DB6B-3FCC-8F37-648E
TEST(ApControllerTest, OpensAndPublishesIt)
{
    ControllerRig rig;
    rig.tickAt(kStart);
    EXPECT_EQ(rig.accessPoint.calls, Calls{kStarted});
    EXPECT_EQ(rig.state.state(), ApState::On);
    EXPECT_EQ(rig.state.fault(), ApFault::None);
}

// uses-cert: stamp GOLD F4BC-1335-70F0-3F44
TEST(ApControllerTest, NeverStartsWithoutAPassphrase)
{
    ControllerRig rig;
    rig.record.stored.reset();
    rig.tickAt(kStart);
    EXPECT_TRUE(rig.accessPoint.calls.empty());
    EXPECT_EQ(rig.state.state(), ApState::Failed);
    EXPECT_EQ(rig.state.fault(), ApFault::NoSecret);
}

// uses-cert: stamp GOLD 6B0C-7203-4110-D536
TEST(ApControllerTest, WaitsBeforeTryingAFailedStartAgain)
{
    ControllerRig rig;
    rig.accessPoint.broken = true;
    rig.tickAt(kStart);
    rig.tickAt(kJustBeforeRetry);
    EXPECT_EQ(rig.accessPoint.calls, Calls{kStarted});
    EXPECT_EQ(rig.state.state(), ApState::Failed);
    EXPECT_EQ(rig.state.fault(), ApFault::Radio);
    rig.accessPoint.broken = false;
    rig.tickAt(kRetryDue);
    EXPECT_EQ(rig.state.state(), ApState::On);
}

// uses-cert: stamp GOLD 5EA3-9A44-7368-8E37
TEST(ApControllerTest, ClosesAfterTheLingerOnAConnectedRadio)
{
    ControllerRig rig;
    rig.tickAt(kStart);
    rig.network.station.connected = true;
    rig.tickAt(kStart);
    rig.tickAt(kCloseDue);
    EXPECT_EQ(rig.accessPoint.calls, (Calls{kStarted, "stop"}));
    EXPECT_EQ(rig.state.state(), ApState::Off);
}

// uses-cert: stamp GOLD F667-278A-D025-8BF7
TEST(ApControllerTest, StaysOnAndRetriesWhenTheCloseFails)
{
    ControllerRig rig;
    rig.tickAt(kStart);
    rig.network.station.connected = true;
    rig.tickAt(kStart);
    rig.accessPoint.broken = true;
    rig.tickAt(kCloseDue);
    EXPECT_EQ(rig.state.state(), ApState::On);
    rig.accessPoint.broken = false;
    rig.tickAt(kCloseDue);
    EXPECT_EQ(rig.accessPoint.calls, (Calls{kStarted, "stop", "stop"}));
    EXPECT_EQ(rig.state.state(), ApState::Off);
}

// uses-cert: stamp GOLD A1C7-F8EF-7359-E279
TEST(ApControllerTest, TouchesNothingDuringAnUpdate)
{
    ControllerRig rig;
    rig.network.update.running = true;
    rig.tickAt(kStart);
    rig.tickAt(kOneHour);
    EXPECT_TRUE(rig.accessPoint.calls.empty());
    EXPECT_EQ(rig.state.state(), ApState::Off);
}

}  // namespace
