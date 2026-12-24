// uses-cert: stamp-file GOLD EE33-616B-931E-963D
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

// uses-cert: stamp GOLD 6ABD-0DDB-FDAC-AD79
TEST(ApControllerTest, OpensAndPublishesIt)
{
    ControllerRig rig;
    rig.tickAt(kStart);
    EXPECT_EQ(rig.accessPoint.calls, Calls{kStarted});
    EXPECT_EQ(rig.state.state(), ApState::On);
    EXPECT_EQ(rig.state.fault(), ApFault::None);
}

// uses-cert: stamp GOLD D313-D993-E6A2-5E15
TEST(ApControllerTest, NeverStartsWithoutAPassphrase)
{
    ControllerRig rig;
    rig.record.held.reset();
    rig.tickAt(kStart);
    EXPECT_TRUE(rig.accessPoint.calls.empty());
    EXPECT_EQ(rig.state.state(), ApState::Failed);
    EXPECT_EQ(rig.state.fault(), ApFault::NoSecret);
}

// uses-cert: stamp GOLD 1135-DCD2-9E90-EF17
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

// uses-cert: stamp GOLD 830E-047C-4B99-B254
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

// uses-cert: stamp GOLD 4FBC-DC03-FC02-289F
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

// uses-cert: stamp GOLD A1BD-1C46-2580-E061
TEST(ApControllerTest, ClosesWhatAFailedStartLeftOnceConnected)
{
    ControllerRig rig;
    rig.accessPoint.broken = true;
    rig.tickAt(kStart);
    rig.accessPoint.broken = false;
    rig.network.station.connected = true;
    rig.tickAt(kStart);
    rig.tickAt(kCloseDue);
    EXPECT_EQ(rig.accessPoint.calls, (Calls{kStarted, "stop"}));
    EXPECT_EQ(rig.state.state(), ApState::Off);
    EXPECT_EQ(rig.state.fault(), ApFault::None);
}

// uses-cert: stamp GOLD D485-CBC1-560D-7715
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
