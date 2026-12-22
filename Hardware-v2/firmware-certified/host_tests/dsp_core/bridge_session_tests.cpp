// uses-cert: stamp-file GOLD EC48-2D72-180C-15EC
/// @file
/// Tests of the bridge session through its controller.

#include <gtest/gtest.h>

#include "bridge_fakes.hpp"

namespace dsp::test {
namespace {

/// The state after the controller looked at its conditions.
// uses-cert: stamp GOLD 22BF-F363-CC9F-FC87
BridgeStatusView supervised(ControlRig& rig)
{
    rig.control.supervise();
    return rig.control.status();
}

/// Expects the bridge closed for this reason.
// uses-cert: stamp GOLD 0C40-D6C5-A663-A57F
void expectClosed(const BridgeStatusView& view, BridgeCloseReason why)
{
    EXPECT_EQ(view.state, BridgeState::Closed);
    EXPECT_FALSE(view.scope.has_value());
    EXPECT_EQ(view.closed, why);
}

// uses-cert: stamp GOLD C407-E772-6EC6-73C1
TEST(BridgeSession, IsClosedAndRefusesAClientAfterBoot)
{
    ControlRig rig;
    expectClosed(rig.control.status(), BridgeCloseReason::None);
    EXPECT_EQ(rig.control.connect(kBridgePeer).error(), BridgeError::Closed);
    EXPECT_FALSE(rig.control.awaitOpen(kShortWait));
    EXPECT_EQ(rig.guards.invalidations, 0);
}

// uses-cert: stamp GOLD B03E-7767-A651-1BDD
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

// uses-cert: stamp GOLD 5987-8980-4E78-B16D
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

// uses-cert: stamp GOLD F911-5E89-BCE9-6552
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

// uses-cert: stamp GOLD DD3A-6B57-D953-2465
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

// uses-cert: stamp GOLD FAED-4D25-32AC-A311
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

// uses-cert: stamp GOLD DC3E-BCBA-C8E7-98A9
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

// uses-cert: stamp GOLD 1937-A6C0-D927-A073
TEST(BridgeSession, KeepsTheFirstReasonOfAClosure)
{
    ControlRig rig;
    EXPECT_TRUE(rig.open().has_value());
    rig.control.close(rig.command);
    rig.control.listenFailed();
    rig.control.disconnect();
    expectClosed(rig.control.status(), BridgeCloseReason::Command);
}

// uses-cert: stamp GOLD 8401-A325-17DD-7FC6
TEST(BridgeSession, TellsTheProgramOrigin)
{
    ControlRig rig;
    rig.origin.markForeign();
    EXPECT_EQ(rig.control.status().program, ProgramOrigin::Foreign);
}

}  // namespace
}  // namespace dsp::test
