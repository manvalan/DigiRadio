// uses-cert: stamp-file GOLD D298-83A3-A779-B709
/// @file
/// Host tests of the settings with which the station joins a mesh network.

#include <gtest/gtest.h>

#include "boot/wifi_roam_constants.hpp"

/// The station scans every channel and takes the strongest node.
// uses-cert: stamp GOLD 0D5F-6360-1B75-EEB4
TEST(StaJoinSettings, ScansEveryChannelAndSortsBySignal)
{
    EXPECT_TRUE(boot::kStaJoinSettings.scanAllChannels);
    EXPECT_TRUE(boot::kStaJoinSettings.sortBySignal);
}

/// The weakest node it accepts is the approved minimum.
// uses-cert: stamp GOLD 39C3-963F-1364-912D
TEST(StaJoinSettings, TheMinimumSignalIsTheApprovedOne)
{
    EXPECT_EQ(boot::kStaJoinSettings.minRssiDbm, boot::kWifiMinJoinRssiDbm);
}

/// The helpers of the mesh, 802.11k and 802.11v, are on, and so is MBO.
// uses-cert: stamp GOLD 0CDD-EFE8-8A19-96E0
TEST(StaJoinSettings, TheMeshHelpersAreOn)
{
    EXPECT_TRUE(boot::kStaJoinSettings.radioMeasurements);
    EXPECT_TRUE(boot::kStaJoinSettings.transitionManagement);
    EXPECT_TRUE(boot::kStaJoinSettings.multiBandOperation);
}
