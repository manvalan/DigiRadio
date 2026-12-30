// uses-cert: stamp-file GOLD 79F9-0787-7E3B-6BE3
/// @file
/// Host tests of the settings with which the station joins a mesh network.

#include <gtest/gtest.h>

#include "boot/roam_types.hpp"
#include "boot/wifi_roam_constants.hpp"

/// The station scans every channel and takes the strongest node.
// uses-cert: stamp GOLD BD91-036A-04A9-5341
TEST(StaJoinSettings, ScansEveryChannelAndSortsBySignal)
{
    EXPECT_TRUE(boot::kStaJoinSettings.scanAllChannels);
    EXPECT_TRUE(boot::kStaJoinSettings.sortBySignal);
}

/// The weakest node it accepts is the approved minimum.
// uses-cert: stamp GOLD CF80-BD53-47C3-79D0
TEST(StaJoinSettings, TheMinimumSignalIsTheApprovedOne)
{
    EXPECT_EQ(boot::kStaJoinSettings.minRssiDbm, boot::kWifiMinJoinRssiDbm);
}

/// The helpers of the mesh, 802.11k and 802.11v, are on, and so is MBO.
// uses-cert: stamp GOLD 8515-FE39-789F-E365
TEST(StaJoinSettings, TheMeshHelpersAreOn)
{
    EXPECT_TRUE(boot::kStaJoinSettings.radioMeasurements);
    EXPECT_TRUE(boot::kStaJoinSettings.transitionManagement);
    EXPECT_TRUE(boot::kStaJoinSettings.multiBandOperation);
}

/// The radio of the station never sleeps: the modem sleep of the driver held
/// the packets for seconds on a slow mesh (R2, rete-lenta-scheda1.md).
// uses-cert: stamp GOLD DB1F-B163-D166-2C72
TEST(StaJoinSettings, TheStationStaysAwake)
{
    EXPECT_EQ(boot::kStaJoinSettings.powerSave, boot::StationPowerSave::None);
}
