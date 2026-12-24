// uses-cert: stamp-file GOLD DC15-09CE-7D71-7887
/// @file
/// When the access point closes, stays or waits after a failure.

#include <gtest/gtest.h>

#include "policy_rig.hpp"

namespace {

using setup_ap::ApCommand;
using setup_ap::ApState;
using setup_ap::NetworkObservation;
using namespace setup_ap_test;

// uses-cert: stamp GOLD 5CF4-9CFF-0CCF-9B5E
TEST(ApClosingTest, ClosesOnceTheLingerHasPassed)
{
    PolicyRig rig;
    EXPECT_EQ(rig.at(kStart, kJoined, ApState::On), ApCommand::Keep);
    EXPECT_EQ(rig.at(kJustBeforeClose, kJoined, ApState::On),
              ApCommand::Keep);
    EXPECT_EQ(rig.at(kCloseDue, kJoined, ApState::On), ApCommand::Close);
}

// uses-cert: stamp GOLD B345-0DD6-698C-81C6
TEST(ApClosingTest, ALossStartsTheLingerAgain)
{
    PolicyRig rig;
    EXPECT_EQ(rig.at(kStart, kJoined, ApState::On), ApCommand::Keep);
    EXPECT_EQ(rig.at(kLossInLinger, kLost, ApState::On), ApCommand::Keep);
    EXPECT_EQ(rig.at(kBackInLinger, kJoined, ApState::On), ApCommand::Keep);
    EXPECT_EQ(rig.at(kCloseDue, kJoined, ApState::On), ApCommand::Keep);
}

// uses-cert: stamp GOLD 56C4-B6AD-E7CB-8750
TEST(ApClosingTest, NeverClosesByTimeWithoutTheNetwork)
{
    PolicyRig rig;
    EXPECT_EQ(rig.at(kStart, kLost, ApState::On), ApCommand::Keep);
    EXPECT_EQ(rig.at(kOneHour, kLost, ApState::On), ApCommand::Keep);
}

// uses-cert: stamp GOLD 9B79-992F-A53E-7613
TEST(ApClosingTest, ClosesAfterAFailureOnceTheNetworkIsBack)
{
    PolicyRig rig;
    rig.policy.onFailure(test_time::at(kStart));
    EXPECT_EQ(rig.at(kStart, kJoined, ApState::Failed), ApCommand::Keep);
    EXPECT_EQ(rig.at(kJustBeforeClose, kJoined, ApState::Failed),
              ApCommand::Keep);
    EXPECT_EQ(rig.at(kCloseDue, kJoined, ApState::Failed),
              ApCommand::Close);
}

// uses-cert: stamp GOLD 5B37-13EA-0799-4085
TEST(ApUpdateTest, NothingChangesDuringAnUpdate)
{
    PolicyRig rig;
    const NetworkObservation unset{core::LinkState::Down,
                                   boot::CredentialPresence::Missing,
                                   setup_ap::UpdateActivity::Running};
    const NetworkObservation joined{core::LinkState::Up,
                                    boot::CredentialPresence::Present,
                                    setup_ap::UpdateActivity::Running};
    EXPECT_EQ(rig.closed(kStart, unset), ApCommand::Keep);
    EXPECT_EQ(rig.at(kJoinedAt, joined, ApState::On), ApCommand::Keep);
    EXPECT_EQ(rig.at(kOneHour, joined, ApState::On), ApCommand::Keep);
    EXPECT_EQ(rig.at(kOneHour, unset, ApState::Failed), ApCommand::Keep);
}

// uses-cert: stamp GOLD 2428-22F2-C5D4-7CBB
TEST(ApRetryTest, WaitsAfterAFailureEvenWithNothingStored)
{
    PolicyRig rig;
    rig.policy.onFailure(test_time::at(kStart));
    EXPECT_EQ(rig.at(kJustBeforeRetry, kUnset, ApState::Failed),
              ApCommand::Keep);
    EXPECT_EQ(rig.at(kRetryDue, kUnset, ApState::Failed), ApCommand::Open);
}

}  // namespace
