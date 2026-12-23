// uses-cert: stamp-file GOLD E078-C251-1065-5770
/// @file
/// Host tests of the service that reads the signal and moves the station.

#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "boot/roaming_service.hpp"
#include "boot/wifi_roam_constants.hpp"
#include "roam_test_constants.hpp"
#include "roaming_fakes.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// The link of the station at the given signal.
// uses-cert: stamp GOLD 7690-BFB6-6DC5-299A
boot::LinkInfo linkAt(core::Level<core::dBm> rssi)
{
    return boot::LinkInfo{rssi, roam_test::kCurrent, roam_test::kChannel};
}

/// A node seen by the scan.
// uses-cert: stamp GOLD 25B3-F498-83E2-8E9E
boot::ApCandidate bestNode()
{
    return boot::ApCandidate{roam_test::kFirst, roam_test::kBest,
                             roam_test::kChannel};
}

/// Runs as many ticks as the policy needs, five seconds apart.
// uses-cert: stamp GOLD 8C8B-E2C1-CBA5-0028
void tickEnough(boot::RoamingService& service)
{
    for (std::uint32_t i = 0; i < boot::kRoamWeakReadingsRequired; ++i) {
        service.tick(at(roam_test::kStart + roam_test::kStep * i));
    }
}

}  // namespace

/// Not connected: no scan and no move.
// uses-cert: stamp GOLD 0A74-D9C0-EF0A-C276
TEST(RoamingService, NothingHappensWhileNotConnected)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, std::nullopt);
    const roam_test::FakeOta ota;
    boot::WifiStatusCell status;
    boot::RoamingService service(station, ota, status);
    tickEnough(service);
    EXPECT_EQ(log.scans, 0);
    EXPECT_TRUE(log.moves.empty());
}

/// A strong signal needs no scan.
// uses-cert: stamp GOLD 6CC0-CB3C-DAF6-AA74
TEST(RoamingService, AStrongSignalIsNeverScanned)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kStrong));
    const roam_test::FakeOta ota;
    boot::WifiStatusCell status;
    boot::RoamingService service(station, ota, status);
    tickEnough(service);
    EXPECT_EQ(log.scans, 0);
}

/// A weak signal and a better node end with one move to that node.
// uses-cert: stamp GOLD 0DC4-F4B0-AB8F-291B
TEST(RoamingService, AWeakSignalMovesToTheBetterNode)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.seeNodes({bestNode()});
    const roam_test::FakeOta ota;
    boot::WifiStatusCell status;
    boot::RoamingService service(station, ota, status);
    tickEnough(service);
    ASSERT_EQ(log.moves.size(), 1U);
    EXPECT_EQ(log.moves.front(), roam_test::kFirst);
    EXPECT_EQ(status.read().roaming.moves, 1U);
}

/// During an update there is no scan and no move.
// uses-cert: stamp GOLD 8D3E-BF54-00DA-40D3
TEST(RoamingService, NothingHappensDuringAnUpdate)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.seeNodes({bestNode()});
    roam_test::FakeOta ota;
    ota.startUpdate();
    boot::WifiStatusCell status;
    boot::RoamingService service(station, ota, status);
    tickEnough(service);
    EXPECT_EQ(log.scans, 0);
    EXPECT_TRUE(log.moves.empty());
}

/// A failed scan is counted and shown, and no move follows.
// uses-cert: stamp GOLD 757A-E840-7B9F-3EA4
TEST(RoamingService, AFailedScanIsReported)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.failScans(boot::BootError::ScanFailed);
    const roam_test::FakeOta ota;
    boot::WifiStatusCell status;
    boot::RoamingService service(station, ota, status);
    tickEnough(service);
    EXPECT_TRUE(log.moves.empty());
    ASSERT_TRUE(status.read().roaming.lastError.has_value());
    EXPECT_EQ(*status.read().roaming.lastError, boot::BootError::ScanFailed);
}

/// A busy radio skips the round: no move, no failure, and the reading does
/// not count as a weak one.
// uses-cert: stamp GOLD FF26-D851-F6D7-AF6F
TEST(RoamingService, ABusyRadioSkipsTheRound)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.seeNodes({bestNode()});
    station.failScans(boot::BootError::ScanBusy);
    const roam_test::FakeOta ota;
    boot::WifiStatusCell status;
    boot::RoamingService service(station, ota, status);
    tickEnough(service);
    EXPECT_FALSE(status.read().roaming.lastError.has_value());
    station.freeScans();
    service.tick(at(roam_test::kStart));
    service.tick(at(roam_test::kStart + roam_test::kStep));
    EXPECT_TRUE(log.moves.empty());
    service.tick(at(roam_test::kStart + roam_test::kStep * 2));
    EXPECT_EQ(log.moves.size(), 1U);
}

/// A move asked while another holds the radio is skipped: no failure, no
/// release, and neither the reading nor a pause is counted.
// uses-cert: stamp GOLD F8E6-92B7-A71E-4EEF
TEST(RoamingService, AMoveOnABusyRadioSkipsTheRound)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.seeNodes({bestNode()});
    station.failMoves(boot::BootError::ScanBusy);
    const roam_test::FakeOta ota;
    boot::WifiStatusCell status;
    boot::RoamingService service(station, ota, status);
    tickEnough(service);
    EXPECT_FALSE(status.read().roaming.lastError.has_value());
    EXPECT_EQ(log.releases, 0);
    station.freeMoves();
    service.tick(at(roam_test::kStart + roam_test::kStep
                        * boot::kRoamWeakReadingsRequired));
    EXPECT_EQ(log.moves.size(), 1U);
}

/// A move that the station refuses is reported and not counted as a move.
// uses-cert: stamp GOLD 4A00-C158-F6B6-16C2
TEST(RoamingService, AFailedMoveIsReported)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.seeNodes({bestNode()});
    station.failMoves(boot::BootError::RoamFailed);
    const roam_test::FakeOta ota;
    boot::WifiStatusCell status;
    boot::RoamingService service(station, ota, status);
    tickEnough(service);
    ASSERT_TRUE(status.read().roaming.lastError.has_value());
    EXPECT_EQ(*status.read().roaming.lastError, boot::BootError::RoamFailed);
    EXPECT_EQ(status.read().roaming.moves, 0U);
}

/// A move that fails gives the pinned node back, so that the station can
/// join any node again.
// uses-cert: stamp GOLD A619-D94D-94C0-ED85
TEST(RoamingService, AFailedMoveReleasesThePinnedNode)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.seeNodes({bestNode()});
    station.failMoves(boot::BootError::RoamFailed);
    const roam_test::FakeOta ota;
    boot::WifiStatusCell status;
    boot::RoamingService service(station, ota, status);
    tickEnough(service);
    EXPECT_EQ(log.releases, 1);
}

/// A move that works does not release anything.
// uses-cert: stamp GOLD 85B0-0335-B3D5-4E5E
TEST(RoamingService, AGoodMoveKeepsThePin)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.seeNodes({bestNode()});
    const roam_test::FakeOta ota;
    boot::WifiStatusCell status;
    boot::RoamingService service(station, ota, status);
    tickEnough(service);
    EXPECT_EQ(log.releases, 0);
}

/// Without a move the scan is not repeated before the scan interval.
// uses-cert: stamp GOLD F249-265C-6562-B403
TEST(RoamingService, TheScanIsNotRepeatedInsideTheInterval)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    const roam_test::FakeOta ota;
    boot::WifiStatusCell status;
    boot::RoamingService service(station, ota, status);
    for (core::Delay<core::ms> offset{0}; offset < boot::kRoamScanInterval;
         offset = offset + boot::kRoamPoll) {
        service.tick(at(roam_test::kStart + offset));
    }
    EXPECT_EQ(log.scans, 1);
    service.tick(at(roam_test::kStart + boot::kRoamScanInterval));
    EXPECT_EQ(log.scans, 2);
}

/// The nodes of the last scan serve the readings that follow it.
// uses-cert: stamp GOLD E458-D2C5-88AE-9130
TEST(RoamingService, TheLastScanServesTheNextReadings)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.seeNodes({bestNode()});
    const roam_test::FakeOta ota;
    boot::WifiStatusCell status;
    boot::RoamingService service(station, ota, status);
    tickEnough(service);
    EXPECT_EQ(log.scans, 1);
    EXPECT_EQ(log.moves.size(), 1U);
}

/// A strong signal makes the service forget the nodes, so that the next weak
/// reading scans again at once, inside the scan interval.
// uses-cert: stamp GOLD 1571-7B68-5C6C-FD7D
TEST(RoamingService, AStrongSignalForgetsTheNodes)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    const roam_test::FakeOta ota;
    boot::WifiStatusCell status;
    boot::RoamingService service(station, ota, status);
    service.tick(at(roam_test::kStart));
    station.moveLinkTo(linkAt(roam_test::kStrong));
    service.tick(at(roam_test::kStart + roam_test::kStep));
    station.moveLinkTo(linkAt(roam_test::kWeak));

    service.tick(at(roam_test::kStart + roam_test::kStep * 2));

    EXPECT_EQ(log.scans, 2);
}

/// After a good move the old nodes are forgotten: the next weak reading
/// scans again at once.
// uses-cert: stamp GOLD A955-30CB-A430-08D1
TEST(RoamingService, AGoodMoveForgetsTheNodes)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.seeNodes({bestNode()});
    const roam_test::FakeOta ota;
    boot::WifiStatusCell status;
    boot::RoamingService service(station, ota, status);
    tickEnough(service);
    ASSERT_EQ(log.moves.size(), 1U);
    ASSERT_EQ(log.scans, 1);

    service.tick(at(roam_test::kStart + roam_test::kStep
                        * boot::kRoamWeakReadingsRequired));

    EXPECT_EQ(log.scans, 2);
}
