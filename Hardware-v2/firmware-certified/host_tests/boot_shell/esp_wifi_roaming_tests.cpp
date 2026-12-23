// uses-cert: stamp-file GOLD BA4A-0E00-B276-FC2D
/// @file
/// Host tests of the roaming interface over the ESP-IDF seam.

#include <gtest/gtest.h>

#include "boot_shell/esp_wifi_roaming.hpp"
#include "fake_esp_roaming_api.hpp"
#include "roam_test_constants.hpp"

namespace {

/// A node seen by the fake scan.
// uses-cert: stamp GOLD 29A4-60D9-E3F1-6657
boot::ApCandidate sampleNode()
{
    return boot::ApCandidate{roam_test::kFirst, roam_test::kBest,
                             roam_test::kChannel};
}

}  // namespace

/// The link of the seam is passed on as it is.
// uses-cert: stamp GOLD 728B-2006-4805-7126
TEST(EspWifiRoaming, PassesTheLinkOn)
{
    boot_shell_test::FakeEspRoamingApi api;
    api.state.link = boot::LinkInfo{roam_test::kWeak, roam_test::kCurrent,
                                    roam_test::kChannel};
    const boot_shell::EspWifiRoaming roaming(api);
    const auto link = roaming.linkInfo();
    ASSERT_TRUE(link.has_value());
    EXPECT_EQ(link->bssid, roam_test::kCurrent);
    EXPECT_EQ(link->rssi, roam_test::kWeak);
}

/// Not connected: no link.
// uses-cert: stamp GOLD FD66-26B6-5A9C-6A9D
TEST(EspWifiRoaming, NoLinkWhenNotConnected)
{
    boot_shell_test::FakeEspRoamingApi api;
    const boot_shell::EspWifiRoaming roaming(api);
    EXPECT_FALSE(roaming.linkInfo().has_value());
}

/// The nodes of the scan are passed on.
// uses-cert: stamp GOLD 79F0-EDCA-6AF0-F7A9
TEST(EspWifiRoaming, PassesTheScanOn)
{
    boot_shell_test::FakeEspRoamingApi api;
    api.state.nodes = {sampleNode()};
    boot_shell::EspWifiRoaming roaming(api);
    const auto nodes = roaming.scan();
    ASSERT_TRUE(nodes.has_value());
    ASSERT_EQ(nodes->size(), 1U);
    EXPECT_EQ(nodes->front().bssid, roam_test::kFirst);
}

/// A failed scan is the error of the core, not the code of ESP-IDF.
// uses-cert: stamp GOLD 4EAE-A5D3-EDA5-B261
TEST(EspWifiRoaming, AFailedScanIsScanFailed)
{
    boot_shell_test::FakeEspRoamingApi api;
    api.state.scanCode = boot_shell::kEspFail;
    boot_shell::EspWifiRoaming roaming(api);
    const auto nodes = roaming.scan();
    ASSERT_FALSE(nodes.has_value());
    EXPECT_EQ(nodes.error(), boot::BootError::ScanFailed);
}

/// A radio taken by another scan is busy, not failed.
// uses-cert: stamp GOLD 452A-F889-97D8-BAF8
TEST(EspWifiRoaming, ATakenRadioIsScanBusy)
{
    boot_shell_test::FakeEspRoamingApi api;
    api.state.scanCode = boot_shell::kEspErrWifiState;
    boot_shell::EspWifiRoaming roaming(api);
    EXPECT_EQ(roaming.scan().error(), boot::BootError::ScanBusy);
}

/// A move reaches the seam with the address given.
// uses-cert: stamp GOLD 80EE-6B47-3B1B-2AD2
TEST(EspWifiRoaming, AMoveReachesTheSeam)
{
    boot_shell_test::FakeEspRoamingApi api;
    boot_shell::EspWifiRoaming roaming(api);
    ASSERT_TRUE(roaming.connectTo(roam_test::kFirst).has_value());
    ASSERT_EQ(api.state.joined.size(), 1U);
    EXPECT_EQ(api.state.joined.front(), roam_test::kFirst);
}

/// A refused move is RoamFailed.
// uses-cert: stamp GOLD 8AE2-4CE6-0CBB-2DF7
TEST(EspWifiRoaming, ARefusedMoveIsRoamFailed)
{
    boot_shell_test::FakeEspRoamingApi api;
    api.state.joinCode = boot_shell::kEspFail;
    boot_shell::EspWifiRoaming roaming(api);
    const auto moved = roaming.connectTo(roam_test::kFirst);
    ASSERT_FALSE(moved.has_value());
    EXPECT_EQ(moved.error(), boot::BootError::RoamFailed);
}

/// The release of the pin reaches the seam.
// uses-cert: stamp GOLD 89E0-55BD-FFD3-1F1E
TEST(EspWifiRoaming, TheReleaseReachesTheSeam)
{
    boot_shell_test::FakeEspRoamingApi api;
    boot_shell::EspWifiRoaming roaming(api);
    ASSERT_TRUE(roaming.releaseNode().has_value());
    EXPECT_EQ(api.state.releases, 1);
}

/// A release that fails is RoamFailed.
// uses-cert: stamp GOLD C361-089E-64E1-6B50
TEST(EspWifiRoaming, AFailedReleaseIsRoamFailed)
{
    boot_shell_test::FakeEspRoamingApi api;
    api.state.releaseCode = boot_shell::kEspFail;
    boot_shell::EspWifiRoaming roaming(api);
    const auto freed = roaming.releaseNode();
    ASSERT_FALSE(freed.has_value());
    EXPECT_EQ(freed.error(), boot::BootError::RoamFailed);
}
