// uses-cert: stamp-file GOLD 41A1-ECC2-ADB6-11B5
/// @file
/// Host tests of the roaming interface over the ESP-IDF seam.

#include <gtest/gtest.h>

#include "boot_shell/esp_wifi_roaming.hpp"
#include "fake_esp_roaming_api.hpp"
#include "roam_test_constants.hpp"

namespace {

/// A node seen by the fake scan.
// uses-cert: stamp GOLD B44D-ED0F-B774-667A
boot::ApCandidate sampleNode()
{
    return boot::ApCandidate{roam_test::kFirst, roam_test::kBest,
                             roam_test::kChannel};
}

}  // namespace

/// The link of the seam is passed on as it is.
// uses-cert: stamp GOLD 9F39-7A3C-F165-BA4B
TEST(EspWifiRoaming, PassesTheLinkOn)
{
    boot_shell_test::FakeEspRoamingApi api;
    api.state.link = boot::LinkInfo{roam_test::kWeak, roam_test::kCurrent,
                                    roam_test::kChannel, roam_test::kSleep};
    boot_shell::ScanTurn turn;
    const boot_shell::EspWifiRoaming roaming(api, turn);
    const auto link = roaming.linkInfo();
    ASSERT_TRUE(link.has_value());
    EXPECT_EQ(link->bssid, roam_test::kCurrent);
    EXPECT_EQ(link->rssi, roam_test::kWeak);
}

/// Not connected: no link.
// uses-cert: stamp GOLD 8AEA-4514-69EF-7506
TEST(EspWifiRoaming, NoLinkWhenNotConnected)
{
    boot_shell_test::FakeEspRoamingApi api;
    boot_shell::ScanTurn turn;
    const boot_shell::EspWifiRoaming roaming(api, turn);
    EXPECT_FALSE(roaming.linkInfo().has_value());
}

/// The nodes of the scan are passed on.
// uses-cert: stamp GOLD 9C28-A0DC-4DCE-87AF
TEST(EspWifiRoaming, PassesTheScanOn)
{
    boot_shell_test::FakeEspRoamingApi api;
    api.state.nodes = {sampleNode()};
    boot_shell::ScanTurn turn;
    boot_shell::EspWifiRoaming roaming(api, turn);
    const auto nodes = roaming.scan();
    ASSERT_TRUE(nodes.has_value());
    ASSERT_EQ(nodes->size(), 1U);
    EXPECT_EQ(nodes->front().bssid, roam_test::kFirst);
}

/// A failed scan is the error of the core, not the code of ESP-IDF.
// uses-cert: stamp GOLD 1EDC-F920-A30D-CE23
TEST(EspWifiRoaming, AFailedScanIsScanFailed)
{
    boot_shell_test::FakeEspRoamingApi api;
    api.state.scanCode = boot_shell::kEspFail;
    boot_shell::ScanTurn turn;
    boot_shell::EspWifiRoaming roaming(api, turn);
    const auto nodes = roaming.scan();
    ASSERT_FALSE(nodes.has_value());
    EXPECT_EQ(nodes.error(), boot::BootError::ScanFailed);
}

/// A radio taken by another scan is busy, not failed.
// uses-cert: stamp GOLD C3AE-62D6-183B-4355
TEST(EspWifiRoaming, ATakenRadioIsScanBusy)
{
    boot_shell_test::FakeEspRoamingApi api;
    api.state.scanCode = boot_shell::kEspErrWifiState;
    boot_shell::ScanTurn turn;
    boot_shell::EspWifiRoaming roaming(api, turn);
    EXPECT_EQ(roaming.scan().error(), boot::BootError::ScanBusy);
}

/// While a scan holds the radio the station is not moved.
// uses-cert: stamp GOLD A729-DDB3-AF03-0722
TEST(EspWifiRoaming, ATakenRadioIsNotMoved)
{
    boot_shell_test::FakeEspRoamingApi api;
    boot_shell::ScanTurn turn;
    boot_shell::EspWifiRoaming roaming(api, turn);
    ASSERT_TRUE(turn.tryTake().has_value());
    EXPECT_EQ(roaming.connectTo(roam_test::kFirst).error(),
              boot::BootError::ScanBusy);
    EXPECT_TRUE(api.state.joined.empty());
    turn.release();
    EXPECT_TRUE(roaming.connectTo(roam_test::kFirst).has_value());
}

/// A move reaches the seam with the address given.
// uses-cert: stamp GOLD 7E9B-0BA5-72ED-6D8B
TEST(EspWifiRoaming, AMoveReachesTheSeam)
{
    boot_shell_test::FakeEspRoamingApi api;
    boot_shell::ScanTurn turn;
    boot_shell::EspWifiRoaming roaming(api, turn);
    ASSERT_TRUE(roaming.connectTo(roam_test::kFirst).has_value());
    ASSERT_EQ(api.state.joined.size(), 1U);
    EXPECT_EQ(api.state.joined.front(), roam_test::kFirst);
}

/// A refused move is RoamFailed.
// uses-cert: stamp GOLD 715B-8497-00F3-BB7A
TEST(EspWifiRoaming, ARefusedMoveIsRoamFailed)
{
    boot_shell_test::FakeEspRoamingApi api;
    api.state.joinCode = boot_shell::kEspFail;
    boot_shell::ScanTurn turn;
    boot_shell::EspWifiRoaming roaming(api, turn);
    const auto moved = roaming.connectTo(roam_test::kFirst);
    ASSERT_FALSE(moved.has_value());
    EXPECT_EQ(moved.error(), boot::BootError::RoamFailed);
}

/// The release of the pin reaches the seam.
// uses-cert: stamp GOLD 4ACF-663B-C8F4-4ECF
TEST(EspWifiRoaming, TheReleaseReachesTheSeam)
{
    boot_shell_test::FakeEspRoamingApi api;
    boot_shell::ScanTurn turn;
    boot_shell::EspWifiRoaming roaming(api, turn);
    ASSERT_TRUE(roaming.releaseNode().has_value());
    EXPECT_EQ(api.state.releases, 1);
}

/// A release that fails is RoamFailed.
// uses-cert: stamp GOLD 95C8-D71D-1080-B316
TEST(EspWifiRoaming, AFailedReleaseIsRoamFailed)
{
    boot_shell_test::FakeEspRoamingApi api;
    api.state.releaseCode = boot_shell::kEspFail;
    boot_shell::ScanTurn turn;
    boot_shell::EspWifiRoaming roaming(api, turn);
    const auto freed = roaming.releaseNode();
    ASSERT_FALSE(freed.has_value());
    EXPECT_EQ(freed.error(), boot::BootError::RoamFailed);
}
