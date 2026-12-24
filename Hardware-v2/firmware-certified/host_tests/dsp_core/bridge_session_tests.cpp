// uses-cert: stamp-file GOLD C758-BF5B-0F1B-E64E
/// @file
/// Tests of the bridge session through its controller.

#include <gtest/gtest.h>

#include "bridge_fakes.hpp"

namespace dsp::test {
namespace {

/// The state after the controller looked at its conditions.
// uses-cert: stamp GOLD 54D8-937D-7A3E-06BF
BridgeStatusView supervised(ControlRig& rig)
{
    rig.control.supervise();
    return rig.control.status();
}

/// Expects the bridge closed for this reason.
// uses-cert: stamp GOLD A3E4-2030-44BA-869A
void expectClosed(const BridgeStatusView& view, BridgeCloseReason why)
{
    EXPECT_EQ(view.state, BridgeState::Closed);
    EXPECT_FALSE(view.scope.has_value());
    EXPECT_EQ(view.closed, why);
}

// uses-cert: stamp GOLD 1464-FE4C-ACF0-B5FF
TEST(BridgeSession, IsClosedAndRefusesAClientAfterBoot)
{
    ControlRig rig;
    expectClosed(rig.control.status(), BridgeCloseReason::None);
    EXPECT_EQ(rig.control.connect(kBridgePeer).error(), BridgeError::Closed);
    EXPECT_FALSE(rig.control.awaitOpen(kShortWait));
    EXPECT_EQ(rig.guards.invalidations, 0);
}

// uses-cert: stamp GOLD 0E4E-B0C4-72BB-660D
TEST(BridgeSession, OpensForOneScopeAndInvalidatesU14)
{
    ControlRig rig;
    EXPECT_TRUE(rig.open(BridgeScope::Program).has_value());
    const auto view = rig.control.status();
    EXPECT_EQ(view.state, BridgeState::Listening);
    EXPECT_EQ(view.scope, BridgeScope::Program);
    EXPECT_TRUE(rig.control.awaitOpen(kShortWait));
    EXPECT_EQ(rig.guards.invalidations, 1);
}

// uses-cert: stamp GOLD 5C62-92D5-E088-AEFF
TEST(BridgeSession, ASecondOpeningChangesNothing)
{
    ControlRig rig;
    EXPECT_TRUE(rig.open().has_value());
    rig.clock.advance(kAlmostIdle);
    EXPECT_EQ(rig.open(BridgeScope::Program).error(),
              BridgeError::AlreadyOpen);
    EXPECT_EQ(rig.control.status().scope, BridgeScope::Parameters);
    rig.clock.advance(kLastMoment);
    expectClosed(supervised(rig), BridgeCloseReason::Idle);
}

// uses-cert: stamp GOLD F95A-56AC-F600-F6C5
TEST(BridgeSession, RefusesToOpenWhileTheGuardsSayNo)
{
    ControlRig rig;
    rig.guards.freeBytes = kShortBlock;
    EXPECT_EQ(rig.open().error(), BridgeError::NoMemory);
    rig.guards.u14 = U14Activity::Busy;
    EXPECT_EQ(rig.open().error(), BridgeError::U14Busy);
    rig.guards.update = true;
    EXPECT_EQ(rig.open().error(), BridgeError::UpdateRunning);
    rig.power.switchOff();
    EXPECT_EQ(rig.open().error(), BridgeError::AnalogOff);
    expectClosed(rig.control.status(), BridgeCloseReason::None);
    EXPECT_EQ(rig.guards.invalidations, 0);
}

// uses-cert: stamp GOLD 4239-6BBF-D5CF-D46F
TEST(BridgeSession, ClosesWhenIdleAndNotBefore)
{
    ControlRig rig;
    EXPECT_TRUE(rig.open().has_value());
    rig.clock.advance(kAlmostIdle);
    EXPECT_EQ(supervised(rig).state, BridgeState::Listening);
    rig.control.activity();
    rig.clock.advance(kAlmostIdle);
    EXPECT_EQ(supervised(rig).state, BridgeState::Listening);
    rig.clock.advance(kLastMoment);
    expectClosed(supervised(rig), BridgeCloseReason::Idle);
}

// uses-cert: stamp GOLD 120F-4F33-8A05-108A
TEST(BridgeSession, ClosesWhenTheSupplyGoesOrAnUpdateStarts)
{
    ControlRig rig;
    EXPECT_TRUE(rig.open().has_value());
    rig.guards.update = true;
    expectClosed(supervised(rig), BridgeCloseReason::UpdateStarted);
    rig.guards.update = false;
    EXPECT_TRUE(rig.open().has_value());
    rig.power.switchOff();
    expectClosed(supervised(rig), BridgeCloseReason::AnalogOff);
}

// uses-cert: stamp GOLD F4D0-9F3D-231C-3FC0
TEST(BridgeSession, ServesOnlyTheNamedPeerOneAtATime)
{
    ControlRig rig;
    EXPECT_TRUE(rig.open().has_value());
    EXPECT_EQ(rig.control.connect(kOtherPeer).error(),
              BridgeError::WrongPeer);
    EXPECT_TRUE(rig.control.connect(kBridgePeer).has_value());
    EXPECT_EQ(rig.control.connect(kBridgePeer).error(), BridgeError::Busy);
    EXPECT_EQ(rig.control.status().state, BridgeState::Connected);
    rig.control.disconnect();
    EXPECT_EQ(rig.control.status().state, BridgeState::Listening);
}

// uses-cert: stamp GOLD D632-14F4-A824-1384
TEST(BridgeSession, KeepsTheFirstReasonOfAClosure)
{
    ControlRig rig;
    EXPECT_TRUE(rig.open().has_value());
    rig.control.close(rig.command);
    rig.control.listenFailed();
    rig.control.disconnect();
    expectClosed(rig.control.status(), BridgeCloseReason::Command);
}

// uses-cert: stamp GOLD 3BB4-FF1E-C1C8-2C31
TEST(BridgeSession, TellsTheProgramOrigin)
{
    ControlRig rig;
    rig.origin.markForeign();
    EXPECT_EQ(rig.control.status().program, ProgramOrigin::Foreign);
}

}  // namespace
}  // namespace dsp::test
