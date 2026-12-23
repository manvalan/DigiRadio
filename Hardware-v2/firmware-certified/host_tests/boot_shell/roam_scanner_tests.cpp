// uses-cert: stamp-file GOLD 415E-0D41-7AEA-D7F7
/// @file
/// The scan of the roaming never waits past its time and never runs beside
/// the one of the page.

#include <optional>

#include <gtest/gtest.h>

#include "boot_shell/roam_scanner.hpp"
#include "fake_roam_scan_api.hpp"
#include "fake_scan_api.hpp"
#include "roam_test_constants.hpp"
#include "setup_ap_shell/radio_scanner.hpp"

namespace boot_shell_test {
namespace {

/// The two scanners over their fake radios and one turn.
// uses-cert: stamp GOLD 0B12-94EB-89A5-7288
class RoamScannerTest : public ::testing::Test {
protected:
    boot_shell::ScanTurn turn_;
    FakeRoamScanApi api_{turn_};
    boot_shell::RoamScanner roaming_{api_, turn_};
    setup_ap_shell_test::FakeScanApi pageApi_{turn_};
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

// uses-cert: stamp GOLD 4AFD-C85C-7116-6CB6
TEST_F(RoamScannerTest, stopsTheRadioAtTheDeadline)
{
    api_.state.end = boot_shell::ScanProgress::Running;
    const auto nodes = roaming_.scan(roam_test::kScanLimit);
    ASSERT_FALSE(nodes.has_value());
    EXPECT_EQ(nodes.error(), boot_shell::kEspErrTimeout);
    EXPECT_EQ(api_.state.stops, 1);
    EXPECT_EQ(api_.forgets(), 1);
    EXPECT_EQ(api_.state.pauses,
              roam_test::kPausesOfTheLimit + roam_test::kPausesOfTheDrain);
}

// uses-cert: stamp GOLD 6FFB-1F4C-AFCE-25F3
TEST_F(RoamScannerTest, givesUpAScanTheRadioFailed)
{
    api_.state.end = boot_shell::ScanProgress::Failed;
    EXPECT_EQ(roaming_.scan(roam_test::kScanLimit).error(),
              boot_shell::kEspFail);
    EXPECT_EQ(api_.state.stops, 0);
    EXPECT_EQ(api_.forgets(), 1);
}

// uses-cert: stamp GOLD EE41-B691-4FC2-D640
TEST_F(RoamScannerTest, doesNotWaitForAScanThatDidNotStart)
{
    api_.state.startCode = boot_shell::kEspErrWifiState;
    EXPECT_EQ(roaming_.scan(roam_test::kScanLimit).error(),
              boot_shell::kEspErrWifiState);
    EXPECT_EQ(api_.state.pauses, 0);
}

// uses-cert: stamp GOLD 9C5D-9CB2-F026-6E2D
TEST_F(RoamScannerTest, isBusyWhileThePageScans)
{
    ASSERT_TRUE(turn_.tryTake().has_value());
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

// uses-cert: stamp GOLD 0E49-0B1C-CA89-E5B0
TEST_F(RoamScannerTest, givesTheTurnBackWhenTheDrainExpires)
{
    api_.state.end = boot_shell::ScanProgress::Running;
    static_cast<void>(roaming_.scan(roam_test::kScanLimit));
    EXPECT_TRUE(turn_.tryTake().has_value());
}

/// The turn is held while a stopped scan has not announced its end.
// uses-cert: stamp GOLD 6C80-CD2C-A7CA-B77F
TEST_F(RoamScannerTest, holdsTheTurnUntilTheStoppedScanEnds)
{
    api_.state.end = boot_shell::ScanProgress::Running;
    api_.state.closesAfter = roam_test::kClosingPauses;
    int busy = 0;
    api_.state.meanwhile = [this, &busy] {
        busy += turn_.tryTake().has_value() ? 0 : 1;
    };
    static_cast<void>(roaming_.scan(roam_test::kScanLimit));
    const int waits =
        roam_test::kPausesOfTheLimit + roam_test::kClosingPauses;
    EXPECT_EQ(api_.state.pauses, waits);
    EXPECT_EQ(busy, waits);
    EXPECT_TRUE(turn_.tryTake().has_value());
}

/// An end that arrives after the drain has expired belongs to the scan that
/// was given up: the next one waits for its own.
// uses-cert: stamp GOLD 75F7-45C0-AA7B-AE71
TEST_F(RoamScannerTest, aLateEndDoesNotCloseTheNextScan)
{
    api_.state.end = boot_shell::ScanProgress::Running;
    static_cast<void>(roaming_.scan(roam_test::kScanLimit));
    api_.state.end = boot_shell::ScanProgress::Done;
    api_.state.meanwhile = [this] {
        if (api_.state.pauses == 1) {
            turn_.announceEnd(boot_shell::ScanProgress::Failed);
        }
    };
    EXPECT_TRUE(roaming_.scan(roam_test::kScanLimit).has_value());
    EXPECT_EQ(api_.state.pauses, roam_test::kScanPauses);
}

}  // namespace
}  // namespace boot_shell_test
