// uses-cert: stamp-file GOLD A0C3-A010-93F8-0206
/// @file
/// The scan of the roaming never waits past its time and never runs beside
/// the one of the page.

#include <optional>
#include <semaphore>

#include <gtest/gtest.h>

#include "boot_shell/roam_scanner.hpp"
#include "fake_roam_scan_api.hpp"
#include "fake_scan_api.hpp"
#include "roam_test_constants.hpp"
#include "setup_ap_shell/radio_scanner.hpp"

namespace boot_shell_test {
namespace {

/// The two scanners over their fake radios and one turn.
// uses-cert: stamp GOLD 8A7B-87F4-E25E-7DFC
class RoamScannerTest : public ::testing::Test {
protected:
    std::binary_semaphore turn_{1};
    FakeRoamScanApi api_;
    boot_shell::RoamScanner roaming_{api_, turn_};
    setup_ap_shell_test::FakeScanApi pageApi_;
    setup_ap_shell::RadioScanner page_{pageApi_, turn_};
};

// uses-cert: stamp GOLD 748C-16EC-6D5F-C3CB
TEST_F(RoamScannerTest, readsTheNodesOfAScanDoneInTime)
{
    const auto nodes = roaming_.scan(roam_test::kScanLimit);
    ASSERT_TRUE(nodes.has_value());
    EXPECT_EQ(nodes->front().bssid, roam_test::kFirst);
    EXPECT_EQ(api_.state.pauses, roam_test::kScanPauses);
    EXPECT_EQ(api_.state.stops, 0);
}

// uses-cert: stamp GOLD A590-58BA-583E-7A1B
TEST_F(RoamScannerTest, stopsTheRadioAtTheDeadline)
{
    api_.state.end = boot_shell::ScanProgress::Running;
    const auto nodes = roaming_.scan(roam_test::kScanLimit);
    ASSERT_FALSE(nodes.has_value());
    EXPECT_EQ(nodes.error(), boot_shell::kEspErrTimeout);
    EXPECT_EQ(api_.state.stops, 1);
    EXPECT_EQ(api_.state.pauses, roam_test::kPausesOfTheLimit);
}

// uses-cert: stamp GOLD 0255-0549-7C4A-E409
TEST_F(RoamScannerTest, givesUpAScanTheRadioFailed)
{
    api_.state.end = boot_shell::ScanProgress::Failed;
    EXPECT_EQ(roaming_.scan(roam_test::kScanLimit).error(),
              boot_shell::kEspFail);
    EXPECT_EQ(api_.state.stops, 1);
}

// uses-cert: stamp GOLD EE41-B691-4FC2-D640
TEST_F(RoamScannerTest, doesNotWaitForAScanThatDidNotStart)
{
    api_.state.startCode = boot_shell::kEspErrWifiState;
    EXPECT_EQ(roaming_.scan(roam_test::kScanLimit).error(),
              boot_shell::kEspErrWifiState);
    EXPECT_EQ(api_.state.pauses, 0);
}

// uses-cert: stamp GOLD 8EB7-334D-3552-4274
TEST_F(RoamScannerTest, isBusyWhileThePageScans)
{
    turn_.acquire();
    EXPECT_EQ(roaming_.scan(roam_test::kScanLimit).error(),
              boot_shell::kEspErrWifiState);
    EXPECT_EQ(api_.state.starts, 0);
    turn_.release();
}

// uses-cert: stamp GOLD 44B6-C219-4031-689E
TEST_F(RoamScannerTest, thePageIsBusyWhileTheRoamingScans)
{
    std::optional<setup_ap::ScanError> seen;
    api_.state.meanwhile = [this, &seen] {
        seen = page_.scanAll(roam_test::kScanLimit).error();
    };
    EXPECT_TRUE(roaming_.scan(roam_test::kScanLimit).has_value());
    EXPECT_EQ(seen, setup_ap::ScanError::Busy);
    EXPECT_EQ(pageApi_.starts(), 0U);
}

// uses-cert: stamp GOLD AB35-8E9B-DE70-F6E1
TEST_F(RoamScannerTest, givesTheTurnBackAfterATimeout)
{
    api_.state.end = boot_shell::ScanProgress::Running;
    static_cast<void>(roaming_.scan(roam_test::kScanLimit));
    EXPECT_TRUE(page_.scanAll(roam_test::kScanLimit).has_value());
}

}  // namespace
}  // namespace boot_shell_test
