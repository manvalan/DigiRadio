// uses-cert: stamp-file GOLD FAAC-370E-71F3-B3EC
/// @file
/// Host tests of the cell that hands the Wi-Fi status from the Wi-Fi task to
/// the tasks that report the health.

#include <cstdint>
#include <thread>

#include <gtest/gtest.h>

#include "boot/roaming_service.hpp"
#include "boot/wifi_roam_constants.hpp"
#include "boot/wifi_status.hpp"
#include "roam_test_constants.hpp"
#include "roaming_fakes.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// Ticks far enough apart that every one scans, and so writes the failure.
// uses-cert: stamp GOLD 6DE9-7439-6BEE-9F56
void tickAndScan(boot::RoamingService& service)
{
    for (std::uint32_t i = 0; i < boot_test::kConcurrentRounds; ++i) {
        service.tick(at(roam_test::kStart + boot::kRoamScanInterval * i));
    }
}

/// Reads the cell as many times as the writer ticks.
// uses-cert: stamp GOLD 0AD4-9BB4-67F5-B164
void readRepeatedly(const boot::WifiStatusCell& status)
{
    for (std::uint32_t i = 0; i < boot_test::kConcurrentRounds; ++i) {
        static_cast<void>(status.read());
    }
}

}  // namespace

/// Before the first publication there is no move and no failure.
// uses-cert: stamp GOLD CAB6-8500-D4A9-FD04
TEST(WifiStatusCell, StartsWithNothingDone)
{
    const boot::WifiStatusCell cell;
    EXPECT_EQ(cell.read().roaming.moves, 0U);
    EXPECT_FALSE(cell.read().roaming.lastError.has_value());
}

/// The cell gives back what was last published.
// uses-cert: stamp GOLD 6554-491C-42C8-7CEE
TEST(WifiStatusCell, GivesBackTheLastRoamingStatus)
{
    boot::WifiStatusCell cell;
    cell.publishRoaming(boot::RoamStats{1, boot::BootError::ScanFailed});
    cell.publishRoaming(boot::RoamStats{2, boot::BootError::RoamFailed});
    EXPECT_EQ(cell.read().roaming.moves, 2U);
    EXPECT_EQ(cell.read().roaming.lastError, boot::BootError::RoamFailed);
}

/// One thread ticks the service while another reads the cell, as the Wi-Fi
/// and HTTP tasks do. Run under ThreadSanitizer it must report nothing.
// uses-cert: stamp GOLD 4EF0-2D73-30D4-A15D
TEST(WifiStatusCell, IsReadWhileTheServiceRuns)
{
    roam_test::StationLog log;
    roam_test::FakeStation station(
        log, boot::LinkInfo{roam_test::kWeak, roam_test::kCurrent,
                            roam_test::kChannel});
    station.failScans(boot::BootError::ScanFailed);
    const roam_test::FakeOta ota;
    boot::WifiStatusCell status;
    boot::RoamingService service(station, ota, status);
    std::thread writer([&service] { tickAndScan(service); });
    std::thread reader([&status] { readRepeatedly(status); });
    writer.join();
    reader.join();
    EXPECT_EQ(status.read().roaming.lastError, boot::BootError::ScanFailed);
}
