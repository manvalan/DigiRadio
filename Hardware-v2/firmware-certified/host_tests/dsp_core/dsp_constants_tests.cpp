// uses-cert: stamp-file GOLD 0268-891C-054F-ACEC
/// @file
/// Host tests that pin the ADAU1452 register values to the data sheet.

#include <gtest/gtest.h>

#include "dsp/dsp_constants.hpp"
#include "dsp_test_constants.hpp"

/// Every register address equals the value of data sheet Rev. D.
// uses-cert: stamp GOLD DE15-D605-E548-17DE
TEST(DspConstants, RegisterAddressesMatchTheDataSheet)
{
    EXPECT_EQ(dsp::kRegPllCtrl0, dsp::test::kPllCtrl0Address);
    EXPECT_EQ(dsp::kRegPllEnable, dsp::test::kPllEnableAddress);
    EXPECT_EQ(dsp::kRegPllLock, dsp::test::kPllLockAddress);
    EXPECT_EQ(dsp::kRegHibernate, dsp::test::kHibernateAddress);
    EXPECT_EQ(dsp::kRegStartCore, dsp::test::kStartCoreAddress);
    EXPECT_EQ(dsp::kRegCoreStatus, dsp::test::kCoreStatusAddress);
    EXPECT_EQ(dsp::kRegPanicFlag, dsp::test::kPanicFlagAddress);
    EXPECT_EQ(dsp::kRegPanicCode, dsp::test::kPanicCodeAddress);
    EXPECT_EQ(dsp::kRegSoftReset, dsp::test::kSoftResetAddress);
    EXPECT_EQ(dsp::kRegSerialByte50, dsp::test::kSerialByte50Address);
}

/// Memory zones, safeload registers and limits equal the data sheet.
// uses-cert: stamp GOLD 5BC8-5256-EED7-AA3F
TEST(DspConstants, ZonesAndLimitsMatchTheDataSheet)
{
    EXPECT_EQ(dsp::kProgramFirst, dsp::test::kProgramFirstAddress);
    EXPECT_EQ(dsp::kProgramEnd, dsp::test::kProgramEndAddress);
    EXPECT_EQ(dsp::kSafeloadData, dsp::test::kSafeloadDataAddress);
    EXPECT_EQ(dsp::kSafeloadTarget, dsp::test::kSafeloadTargetAddress);
    EXPECT_EQ(dsp::kSafeloadCount, dsp::test::kSafeloadCountAddress);
    EXPECT_EQ(dsp::kSafeloadMaxWords, dsp::test::kSafeloadWords);
    EXPECT_EQ(dsp::kBlockMaxBytes, dsp::test::kBlockMaxBytes);
}

/// The two health values the checks wait for.
// uses-cert: stamp GOLD A7D0-0682-3196-D681
TEST(DspConstants, ExpectedStatusValuesMatchTheBoardFindings)
{
    EXPECT_EQ(dsp::kPllCtrl0PowerOn, dsp::test::kPllCtrl0PowerOn);
    EXPECT_EQ(dsp::kPllLockedFlag, dsp::test::kPllLocked);
    EXPECT_EQ(dsp::kCoreRunningValue, dsp::test::kCoreRunning);
}

/// The waits and the slave-select toggles of the SPI-only boot.
// uses-cert: stamp GOLD 0B33-246F-AF1B-0AB6
TEST(DspConstants, SpiBootTimingMatchesTheDataSheet)
{
    EXPECT_EQ(dsp::kResetLowMs, dsp::test::kResetLowWaitMs);
    EXPECT_EQ(dsp::kPllLockWaitMs, dsp::test::kLockWaitMs);
    EXPECT_EQ(dsp::kSpiToggleWrites, dsp::test::kToggleWrites);
}
