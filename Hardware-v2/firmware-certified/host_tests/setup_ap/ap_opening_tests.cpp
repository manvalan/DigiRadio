// uses-cert: stamp-file GOLD F4BF-FE2E-ABF1-1D3F
/// @file
/// When the access point opens.

#include <gtest/gtest.h>

#include "policy_rig.hpp"

namespace {

using setup_ap::ApCommand;
using namespace setup_ap_test;

// uses-cert: stamp GOLD DE20-3673-AB8F-5CC7
TEST(ApOpeningTest, OpensAtOnceWhenNothingIsStored)
{
    PolicyRig rig;
    EXPECT_EQ(rig.closed(kStart, kUnset), ApCommand::Open);
}

// uses-cert: stamp GOLD D58C-C74F-7F96-A43A
TEST(ApOpeningTest, WaitsTheWholeDelayWhenCredentialsAreStored)
{
    PolicyRig rig;
    EXPECT_EQ(rig.closed(kStart, kLost), ApCommand::Keep);
    EXPECT_EQ(rig.closed(kJustBeforeOpen, kLost), ApCommand::Keep);
    EXPECT_EQ(rig.closed(kOpenDue, kLost), ApCommand::Open);
}

// uses-cert: stamp GOLD A41B-4057-0184-7D8E
TEST(ApOpeningTest, CountsAgainFromTheLastLoss)
{
    PolicyRig rig;
    EXPECT_EQ(rig.closed(kStart, kLost), ApCommand::Keep);
    EXPECT_EQ(rig.closed(kJoinedAt, kJoined), ApCommand::Keep);
    EXPECT_EQ(rig.closed(kLostAgainAt, kLost), ApCommand::Keep);
    EXPECT_EQ(rig.closed(kJustBeforeSecondDue, kLost), ApCommand::Keep);
    EXPECT_EQ(rig.closed(kSecondDue, kLost), ApCommand::Open);
}

// uses-cert: stamp GOLD D154-D2FA-588A-578C
TEST(ApOpeningTest, NeverOpensOnAConnectedRadio)
{
    PolicyRig rig;
    EXPECT_EQ(rig.closed(kStart, kJoined), ApCommand::Keep);
    EXPECT_EQ(rig.closed(kOneHour, kJoined), ApCommand::Keep);
}

}  // namespace
