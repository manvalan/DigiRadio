// uses-cert: stamp-file GOLD 9A52-86BA-82C3-662F
/// @file
/// When the access point opens.

#include <gtest/gtest.h>

#include "policy_rig.hpp"

namespace {

using setup_ap::ApCommand;
using namespace setup_ap_test;

// uses-cert: stamp GOLD 393B-C4C8-A111-9D10
TEST(ApOpeningTest, OpensAtOnceWhenNothingIsStored)
{
    PolicyRig rig;
    EXPECT_EQ(rig.closed(kStart, kUnset), ApCommand::Open);
}

// uses-cert: stamp GOLD 4EA7-FCE9-DE01-4E5B
TEST(ApOpeningTest, WaitsTheWholeDelayWhenCredentialsAreStored)
{
    PolicyRig rig;
    EXPECT_EQ(rig.closed(kStart, kLost), ApCommand::Keep);
    EXPECT_EQ(rig.closed(kJustBeforeOpen, kLost), ApCommand::Keep);
    EXPECT_EQ(rig.closed(kOpenDue, kLost), ApCommand::Open);
}

// uses-cert: stamp GOLD 5524-E093-8C79-D55C
TEST(ApOpeningTest, CountsAgainFromTheLastLoss)
{
    PolicyRig rig;
    EXPECT_EQ(rig.closed(kStart, kLost), ApCommand::Keep);
    EXPECT_EQ(rig.closed(kJoinedAt, kJoined), ApCommand::Keep);
    EXPECT_EQ(rig.closed(kLostAgainAt, kLost), ApCommand::Keep);
    EXPECT_EQ(rig.closed(kJustBeforeSecondDue, kLost), ApCommand::Keep);
    EXPECT_EQ(rig.closed(kSecondDue, kLost), ApCommand::Open);
}

// uses-cert: stamp GOLD 7C9D-D005-BC89-CBE7
TEST(ApOpeningTest, NeverOpensOnAConnectedRadio)
{
    PolicyRig rig;
    EXPECT_EQ(rig.closed(kStart, kJoined), ApCommand::Keep);
    EXPECT_EQ(rig.closed(kOneHour, kJoined), ApCommand::Keep);
}

}  // namespace
