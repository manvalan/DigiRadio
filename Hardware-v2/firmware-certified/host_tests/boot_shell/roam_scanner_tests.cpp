// uses-cert: stamp-file GOLD 7583-CC8C-B4B6-81CC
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
// uses-cert: stamp GOLD 4E71-3A4C-4EF7-9A02
class RoamScannerTest : public ::testing::Test {
protected:
    boot_shell::ScanTurn turn_;
    FakeRoamScanApi api_{turn_};
    boot_shell::RoamScanner roaming_{api_, turn_};
    setup_ap_shell_test::FakeScanApi pageApi_{turn_};
    setup_ap_shell::RadioScanner page_{pageApi_, turn_};
};

// uses-cert: stamp GOLD 0A5A-3126-569A-87D7
TEST_F(RoamScannerTest, readsTheNodesOfAScanDoneInTime)
{
    const auto nodes = roaming_.scan(roam_test::kScanLimit);
    ASSERT_TRUE(nodes.has_value());
    EXPECT_EQ(nodes->front().bssid, roam_test::kFirst);
    EXPECT_EQ(api_.state.pauses, roam_test::kScanPauses);
    EXPECT_EQ(api_.state.stops, 0);
}

// uses-cert: stamp GOLD D0A9-737F-4D22-E7FA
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

// uses-cert: stamp GOLD 5082-511B-8A6D-9110
TEST_F(RoamScannerTest, givesUpAScanTheRadioFailed)
{
    api_.state.end = boot_shell::ScanProgress::Failed;
    EXPECT_EQ(roaming_.scan(roam_test::kScanLimit).error(),
              boot_shell::kEspFail);
    EXPECT_EQ(api_.state.stops, 0);
    EXPECT_EQ(api_.forgets(), 1);
}

// uses-cert: stamp GOLD 8938-5764-A0CD-8DE3
TEST_F(RoamScannerTest, doesNotWaitForAScanThatDidNotStart)
{
    api_.state.startCode = boot_shell::kEspErrWifiState;
    EXPECT_EQ(roaming_.scan(roam_test::kScanLimit).error(),
              boot_shell::kEspErrWifiState);
    EXPECT_EQ(api_.state.pauses, 0);
}

// uses-cert: stamp GOLD B41A-92F9-E1AB-17F3
TEST_F(RoamScannerTest, isBusyWhileThePageScans)
{
    ASSERT_TRUE(turn_.tryTake().has_value());
    EXPECT_EQ(roaming_.scan(roam_test::kScanLimit).error(),
              boot_shell::kEspErrWifiState);
    EXPECT_EQ(api_.state.starts, 0);
    turn_.release();
}

// uses-cert: stamp GOLD 63F2-B8CD-ED90-EE0A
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

// uses-cert: stamp GOLD 3011-3AA6-2CA7-E556
TEST_F(RoamScannerTest, givesTheTurnBackWhenTheDrainExpires)
{
    api_.state.end = boot_shell::ScanProgress::Running;
    static_cast<void>(roaming_.scan(roam_test::kScanLimit));
    EXPECT_TRUE(turn_.tryTake().has_value());
}

/// The turn is held while a stopped scan has not announced its end.
// uses-cert: stamp GOLD 690E-8B28-44A0-CA50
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
// uses-cert: stamp GOLD 158D-6605-2FDC-4725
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
