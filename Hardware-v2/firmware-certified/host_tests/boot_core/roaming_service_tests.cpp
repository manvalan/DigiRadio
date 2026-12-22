// uses-cert: stamp-file GOLD CAC1-2F86-CCCB-E7A7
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
// uses-cert: stamp GOLD C902-9C38-B91C-C84D
TEST(RoamingService, NothingHappensWhileNotConnected)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, std::nullopt);
    const roam_test::FakeOta ota;
    boot::RoamingService service(station, ota);
    tickEnough(service);
    EXPECT_EQ(log.scans, 0);
    EXPECT_TRUE(log.moves.empty());
}

/// A strong signal needs no scan.
// uses-cert: stamp GOLD 22EA-6BEA-EFB8-3FB8
TEST(RoamingService, AStrongSignalIsNeverScanned)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kStrong));
    const roam_test::FakeOta ota;
    boot::RoamingService service(station, ota);
    tickEnough(service);
    EXPECT_EQ(log.scans, 0);
}

/// A weak signal and a better node end with one move to that node.
// uses-cert: stamp GOLD 05C9-F518-573B-FD23
TEST(RoamingService, AWeakSignalMovesToTheBetterNode)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.seeNodes({bestNode()});
    const roam_test::FakeOta ota;
    boot::RoamingService service(station, ota);
    tickEnough(service);
    ASSERT_EQ(log.moves.size(), 1U);
    EXPECT_EQ(log.moves.front(), roam_test::kFirst);
    EXPECT_EQ(service.stats().moves, 1U);
}

/// During an update there is no scan and no move.
// uses-cert: stamp GOLD A405-04EC-1B36-30CE
TEST(RoamingService, NothingHappensDuringAnUpdate)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.seeNodes({bestNode()});
    roam_test::FakeOta ota;
    ota.startUpdate();
    boot::RoamingService service(station, ota);
    tickEnough(service);
    EXPECT_EQ(log.scans, 0);
    EXPECT_TRUE(log.moves.empty());
}

/// A failed scan is counted and shown, and no move follows.
// uses-cert: stamp GOLD E293-0862-4733-99F9
TEST(RoamingService, AFailedScanIsReported)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.failScans(boot::BootError::ScanFailed);
    const roam_test::FakeOta ota;
    boot::RoamingService service(station, ota);
    tickEnough(service);
    EXPECT_TRUE(log.moves.empty());
    ASSERT_TRUE(service.stats().lastError.has_value());
    EXPECT_EQ(*service.stats().lastError, boot::BootError::ScanFailed);
}

/// A move that the station refuses is reported and not counted as a move.
// uses-cert: stamp GOLD DC5D-5E7E-3FE9-D7E8
TEST(RoamingService, AFailedMoveIsReported)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.seeNodes({bestNode()});
    station.failMoves(boot::BootError::RoamFailed);
    const roam_test::FakeOta ota;
    boot::RoamingService service(station, ota);
    tickEnough(service);
    ASSERT_TRUE(service.stats().lastError.has_value());
    EXPECT_EQ(*service.stats().lastError, boot::BootError::RoamFailed);
    EXPECT_EQ(service.stats().moves, 0U);
}

/// A move that fails gives the pinned node back, so that the station can
/// join any node again.
// uses-cert: stamp GOLD 988B-3F4F-E755-0086
TEST(RoamingService, AFailedMoveReleasesThePinnedNode)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.seeNodes({bestNode()});
    station.failMoves(boot::BootError::RoamFailed);
    const roam_test::FakeOta ota;
    boot::RoamingService service(station, ota);
    tickEnough(service);
    EXPECT_EQ(log.releases, 1);
}

/// A move that works does not release anything.
// uses-cert: stamp GOLD D4FD-B09F-E7D7-3347
TEST(RoamingService, AGoodMoveKeepsThePin)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.seeNodes({bestNode()});
    const roam_test::FakeOta ota;
    boot::RoamingService service(station, ota);
    tickEnough(service);
    EXPECT_EQ(log.releases, 0);
}

/// Without a move the scan is not repeated before the scan interval.
// uses-cert: stamp GOLD 81EC-ED16-A6CE-21C5
TEST(RoamingService, TheScanIsNotRepeatedInsideTheInterval)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    const roam_test::FakeOta ota;
    boot::RoamingService service(station, ota);
    for (core::Delay<core::ms> offset{0}; offset < boot::kRoamScanInterval;
         offset = offset + boot::kRoamPoll) {
        service.tick(at(roam_test::kStart + offset));
    }
    EXPECT_EQ(log.scans, 1);
    service.tick(at(roam_test::kStart + boot::kRoamScanInterval));
    EXPECT_EQ(log.scans, 2);
}

/// The nodes of the last scan serve the readings that follow it.
// uses-cert: stamp GOLD 3FB6-34BB-FFFA-35F1
TEST(RoamingService, TheLastScanServesTheNextReadings)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.seeNodes({bestNode()});
    const roam_test::FakeOta ota;
    boot::RoamingService service(station, ota);
    tickEnough(service);
    EXPECT_EQ(log.scans, 1);
    EXPECT_EQ(log.moves.size(), 1U);
}

/// A strong signal makes the service forget the nodes, so that the next weak
/// reading scans again at once, inside the scan interval.
// uses-cert: stamp GOLD C54F-2D08-5673-3C05
TEST(RoamingService, AStrongSignalForgetsTheNodes)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    const roam_test::FakeOta ota;
    boot::RoamingService service(station, ota);
    service.tick(at(roam_test::kStart));
    station.moveLinkTo(linkAt(roam_test::kStrong));
    service.tick(at(roam_test::kStart + roam_test::kStep));
    station.moveLinkTo(linkAt(roam_test::kWeak));

    service.tick(at(roam_test::kStart + roam_test::kStep * 2));

    EXPECT_EQ(log.scans, 2);
}

/// After a good move the old nodes are forgotten: the next weak reading
/// scans again at once.
// uses-cert: stamp GOLD 3480-95A1-E44D-DBD8
TEST(RoamingService, AGoodMoveForgetsTheNodes)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(log, linkAt(roam_test::kWeak));
    station.seeNodes({bestNode()});
    const roam_test::FakeOta ota;
    boot::RoamingService service(station, ota);
    tickEnough(service);
    ASSERT_EQ(log.moves.size(), 1U);
    ASSERT_EQ(log.scans, 1);

    service.tick(at(roam_test::kStart + roam_test::kStep
                        * boot::kRoamWeakReadingsRequired));

    EXPECT_EQ(log.scans, 2);
}
