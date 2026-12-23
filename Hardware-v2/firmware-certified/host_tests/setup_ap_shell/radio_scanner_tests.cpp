// uses-cert: stamp-file GOLD E6DC-F85A-D5AA-698E
/// @file
/// The scan never waits past its time, and one runs at a time.

#include <gtest/gtest.h>

#include "fake_scan_api.hpp"
#include "setup_ap_shell/radio_scanner.hpp"

namespace setup_ap_shell_test {
namespace {

using setup_ap::ScanError;
using setup_ap_shell::ScanProgress;

/// The scanner over the fake radio.
// uses-cert: stamp GOLD EB93-EFA9-01EE-F21B
class RadioScannerTest : public ::testing::Test {
protected:
    FakeScanApi api_;
    setup_ap_shell::RadioScanner scanner_{api_};
};

// uses-cert: stamp GOLD 509C-9865-E962-12C4
TEST_F(RadioScannerTest, waitsForTheEndAndReadsTheRecords)
{
    EXPECT_TRUE(scanner_.scanAll(kScanLimit).has_value());
    EXPECT_EQ(api_.pauses(), kPausesOfAScan);
    EXPECT_EQ(api_.stops(), 0U);
}

// uses-cert: stamp GOLD 85D9-AC34-FD80-C21B
TEST_F(RadioScannerTest, stopsTheRadioAtTheDeadline)
{
    api_.endsAs(ScanProgress::Running);
    const auto records = scanner_.scanAll(kScanLimit);
    ASSERT_FALSE(records.has_value());
    EXPECT_EQ(records.error(), ScanError::Timeout);
    EXPECT_EQ(api_.stops(), 1U);
    EXPECT_EQ(api_.pauses(), kPausesOfTheLimit);
}

// uses-cert: stamp GOLD 8902-A553-32CE-7C6C
TEST_F(RadioScannerTest, reportsAScanTheRadioFailed)
{
    api_.endsAs(ScanProgress::Failed);
    EXPECT_EQ(scanner_.scanAll(kScanLimit).error(), ScanError::Radio);
    EXPECT_EQ(api_.stops(), 1U);
}

// uses-cert: stamp GOLD 2EA7-A8F9-D815-F484
TEST_F(RadioScannerTest, doesNotWaitForAScanThatDidNotStart)
{
    api_.refuses(ScanError::Busy);
    EXPECT_EQ(scanner_.scanAll(kScanLimit).error(), ScanError::Busy);
    EXPECT_EQ(api_.pauses(), 0U);
}

// uses-cert: stamp GOLD F77B-FE32-C287-CC6C
TEST_F(RadioScannerTest, isBusyWhileAnotherHoldsTheTurn)
{
    scanner_.scanTurn().acquire();
    EXPECT_EQ(scanner_.scanAll(kScanLimit).error(), ScanError::Busy);
    EXPECT_EQ(api_.starts(), 0U);
    scanner_.scanTurn().release();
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
