// uses-cert: stamp-file GOLD 0553-A87F-BAAD-EC98
/// @file
/// When the access point closes, stays or waits after a failure.

#include <gtest/gtest.h>

#include "policy_rig.hpp"

namespace {

using setup_ap::ApCommand;
using setup_ap::ApState;
using setup_ap::NetworkObservation;
using namespace setup_ap_test;

// uses-cert: stamp GOLD 2209-8916-F6F9-C6C1
TEST(ApClosingTest, ClosesOnceTheLingerHasPassed)
{
    PolicyRig rig;
    EXPECT_EQ(rig.at(kStart, kJoined, ApState::On), ApCommand::Keep);
    EXPECT_EQ(rig.at(kJustBeforeClose, kJoined, ApState::On),
              ApCommand::Keep);
    EXPECT_EQ(rig.at(kCloseDue, kJoined, ApState::On), ApCommand::Close);
}

// uses-cert: stamp GOLD 5641-BF51-A2C5-3D7A
TEST(ApClosingTest, ALossStartsTheLingerAgain)
{
    PolicyRig rig;
    EXPECT_EQ(rig.at(kStart, kJoined, ApState::On), ApCommand::Keep);
    EXPECT_EQ(rig.at(kLossInLinger, kLost, ApState::On), ApCommand::Keep);
    EXPECT_EQ(rig.at(kBackInLinger, kJoined, ApState::On), ApCommand::Keep);
    EXPECT_EQ(rig.at(kCloseDue, kJoined, ApState::On), ApCommand::Keep);
}

// uses-cert: stamp GOLD A9BE-15AE-AF71-E03D
TEST(ApClosingTest, NeverClosesByTimeWithoutTheNetwork)
{
    PolicyRig rig;
    EXPECT_EQ(rig.at(kStart, kLost, ApState::On), ApCommand::Keep);
    EXPECT_EQ(rig.at(kOneHour, kLost, ApState::On), ApCommand::Keep);
}

// uses-cert: stamp GOLD D9A1-9ACD-E0C8-710D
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

// uses-cert: stamp GOLD DEAD-A927-27E8-4745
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

// uses-cert: stamp GOLD 0BCE-F19C-A70B-69D4
TEST(ApRetryTest, WaitsAfterAFailureEvenWithNothingStored)
{
    PolicyRig rig;
    rig.policy.onFailure(test_time::at(kStart));
    EXPECT_EQ(rig.at(kJustBeforeRetry, kUnset, ApState::Failed),
              ApCommand::Keep);
    EXPECT_EQ(rig.at(kRetryDue, kUnset, ApState::Failed), ApCommand::Open);
}

}  // namespace
