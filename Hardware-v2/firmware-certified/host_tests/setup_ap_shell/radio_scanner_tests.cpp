// uses-cert: stamp-file GOLD 79B1-4419-9464-3C01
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
// uses-cert: stamp GOLD 0AA5-96A4-BB7B-FC4C
class RadioScannerTest : public ::testing::Test {
protected:
    boot_shell::ScanTurn turn_;
    FakeScanApi api_{turn_};
    setup_ap_shell::RadioScanner scanner_{api_, turn_};
};

// uses-cert: stamp GOLD 509C-9865-E962-12C4
TEST_F(RadioScannerTest, waitsForTheEndAndReadsTheRecords)
{
    EXPECT_TRUE(scanner_.scanAll(kScanLimit).has_value());
    EXPECT_EQ(api_.pauses(), kPausesOfAScan);
    EXPECT_EQ(api_.stops(), 0U);
}

// uses-cert: stamp GOLD D809-1085-385B-E0F5
TEST_F(RadioScannerTest, stopsTheRadioAtTheDeadline)
{
    api_.endsAs(ScanProgress::Running);
    const auto records = scanner_.scanAll(kScanLimit);
    ASSERT_FALSE(records.has_value());
    EXPECT_EQ(records.error(), ScanError::Timeout);
    EXPECT_EQ(api_.stops(), 1U);
    EXPECT_EQ(api_.pauses(), kPausesOfTheLimit + 1);
}

// uses-cert: stamp GOLD D51B-2265-E72A-D73E
TEST_F(RadioScannerTest, reportsAScanTheRadioFailed)
{
    api_.endsAs(ScanProgress::Failed);
    EXPECT_EQ(scanner_.scanAll(kScanLimit).error(), ScanError::Radio);
    EXPECT_EQ(api_.stops(), 0U);
}

// uses-cert: stamp GOLD 2EA7-A8F9-D815-F484
TEST_F(RadioScannerTest, doesNotWaitForAScanThatDidNotStart)
{
    api_.refuses(ScanError::Busy);
    EXPECT_EQ(scanner_.scanAll(kScanLimit).error(), ScanError::Busy);
    EXPECT_EQ(api_.pauses(), 0U);
}

// uses-cert: stamp GOLD 557C-316E-36C3-ACC3
TEST_F(RadioScannerTest, isBusyWhileAnotherHoldsTheTurn)
{
    ASSERT_TRUE(turn_.tryTake().has_value());
    EXPECT_EQ(scanner_.scanAll(kScanLimit).error(), ScanError::Busy);
    EXPECT_EQ(api_.starts(), 0U);
    turn_.release();
}

// uses-cert: stamp GOLD 111D-727D-4DAE-6608
TEST_F(RadioScannerTest, givesTheTurnBackAfterAFailure)
{
    api_.endsAs(ScanProgress::Running);
    static_cast<void>(scanner_.scanAll(kScanLimit));
    api_.endsAs(ScanProgress::Done);
    EXPECT_TRUE(scanner_.scanAll(kScanLimit).has_value());
}

}  // namespace
}  // namespace setup_ap_shell_test
