// uses-cert: stamp-file GOLD 9AB3-E937-3B74-EB07
/// @file
/// The scan never waits past its time, and one runs at a time.

#include <gtest/gtest.h>

#include "fake_scan_api.hpp"
#include "setup_ap_shell/radio_scanner.hpp"

namespace setup_ap_shell_test {
namespace {

using setup_ap::ScanError;
using boot_shell::ScanProgress;

/// The scanner over the fake radio.
// uses-cert: stamp GOLD EA0E-3136-2906-8997
class RadioScannerTest : public ::testing::Test {
protected:
    boot_shell::ScanTurn turn_;
    FakeScanApi api_{turn_};
    setup_ap_shell::RadioScanner scanner_{api_, turn_};
};

// uses-cert: stamp GOLD A286-B412-83BC-1FF8
TEST_F(RadioScannerTest, waitsForTheEndAndReadsTheRecords)
{
    EXPECT_TRUE(scanner_.scanAll(kScanLimit).has_value());
    EXPECT_EQ(api_.pauses(), kPausesOfAScan);
    EXPECT_EQ(api_.stops(), 0U);
}

// uses-cert: stamp GOLD 36EF-F058-F6FC-2362
TEST_F(RadioScannerTest, stopsTheRadioAtTheDeadline)
{
    api_.endsAs(ScanProgress::Running);
    const auto records = scanner_.scanAll(kScanLimit);
    ASSERT_FALSE(records.has_value());
    EXPECT_EQ(records.error(), ScanError::Timeout);
    EXPECT_EQ(api_.stops(), 1U);
    EXPECT_EQ(api_.pauses(), kPausesOfTheLimit + 1);
}

// uses-cert: stamp GOLD 049F-6C6B-2E7E-6E50
TEST_F(RadioScannerTest, reportsAScanTheRadioFailed)
{
    api_.endsAs(ScanProgress::Failed);
    EXPECT_EQ(scanner_.scanAll(kScanLimit).error(), ScanError::Radio);
    EXPECT_EQ(api_.stops(), 0U);
}

// uses-cert: stamp GOLD 5932-4D5F-A45B-F2BB
TEST_F(RadioScannerTest, doesNotWaitForAScanThatDidNotStart)
{
    api_.refuses(ScanError::Busy);
    EXPECT_EQ(scanner_.scanAll(kScanLimit).error(), ScanError::Busy);
    EXPECT_EQ(api_.pauses(), 0U);
}

// uses-cert: stamp GOLD 52CF-A17D-70BA-82B4
TEST_F(RadioScannerTest, isBusyWhileAnotherHoldsTheTurn)
{
    ASSERT_TRUE(turn_.tryTake().has_value());
    EXPECT_EQ(scanner_.scanAll(kScanLimit).error(), ScanError::Busy);
    EXPECT_EQ(api_.starts(), 0U);
    turn_.release();
}

// uses-cert: stamp GOLD 3B40-89AD-4E49-CD96
TEST_F(RadioScannerTest, givesTheTurnBackAfterAFailure)
{
    api_.endsAs(ScanProgress::Running);
    static_cast<void>(scanner_.scanAll(kScanLimit));
    api_.endsAs(ScanProgress::Done);
    EXPECT_TRUE(scanner_.scanAll(kScanLimit).has_value());
}

}  // namespace
}  // namespace setup_ap_shell_test
