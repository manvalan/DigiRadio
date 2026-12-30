// uses-cert: stamp-file GOLD 367E-7124-CCEA-D07F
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
// uses-cert: stamp GOLD 4167-3946-E75B-69C5
boot::LinkInfo linkAt(core::Level<core::dBm> rssi)
{
    return boot::LinkInfo{rssi, roam_test::kCurrent, roam_test::kChannel,
                          roam_test::kSleep};
}

/// A node seen by the scan.
// uses-cert: stamp GOLD 4E55-41DA-9272-4A8B
boot::ApCandidate bestNode()
{
    return boot::ApCandidate{roam_test::kFirst, roam_test::kBest,
                             roam_test::kChannel};
}

/// Runs as many ticks as the policy needs, five seconds apart.
// uses-cert: stamp GOLD DA8C-9E11-84DE-58B1
void tickEnough(boot::RoamingService& service)
{
    for (std::uint32_t i = 0; i < boot::kRoamWeakReadingsRequired; ++i) {
        service.tick(at(roam_test::kStart + roam_test::kStep * i));
    }
}

}  // namespace

/// Not connected: no scan and no move.
// uses-cert: stamp GOLD 44CC-F241-6D6A-BEA0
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
// uses-cert: stamp GOLD 9FC5-BF3C-01E7-106A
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
// uses-cert: stamp GOLD 9649-3E13-44B3-ADB0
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
// uses-cert: stamp GOLD 29F8-AE75-5DDC-3DCD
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
// uses-cert: stamp GOLD 3C2A-A6D1-D475-B2AD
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
// uses-cert: stamp GOLD 97D2-5436-9CCB-4810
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
// uses-cert: stamp GOLD D860-80D9-CFBF-F25B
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
// uses-cert: stamp GOLD 5481-0456-657C-5CF6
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
// uses-cert: stamp GOLD 3EF8-5F3D-4344-E15F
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
// uses-cert: stamp GOLD 42B6-B508-C393-4A23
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
// uses-cert: stamp GOLD 1144-D381-36B8-E9BA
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
// uses-cert: stamp GOLD 2D29-8A0C-9B9D-8278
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
// uses-cert: stamp GOLD 7B0F-D0FB-64F9-6A84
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
// uses-cert: stamp GOLD 0C9C-E0A3-5142-46B5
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
