// uses-cert: stamp-file GOLD 2B93-25E6-05D4-58E4
/// @file
/// Host tests that pin the ADAU1452 register values to the data sheet.

#include <gtest/gtest.h>

#include "dsp/dsp_constants.hpp"
#include "dsp_test_constants.hpp"

/// Every register address equals the value of data sheet Rev. D.
// uses-cert: stamp GOLD 2A21-2BAE-5C95-06A9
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
// uses-cert: stamp GOLD CEFE-39F2-A82E-1408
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
// uses-cert: stamp GOLD 1143-26AD-A592-5F2E
TEST(DspConstants, ExpectedStatusValuesMatchTheBoardFindings)
{
    EXPECT_EQ(dsp::kPllCtrl0PowerOn, dsp::test::kPllCtrl0PowerOn);
    EXPECT_EQ(dsp::kPllLockedFlag, dsp::test::kPllLocked);
    EXPECT_EQ(dsp::kCoreRunningValue, dsp::test::kCoreRunning);
}

/// The waits and the slave-select toggles of the SPI-only boot.
// uses-cert: stamp GOLD B9F7-62BC-312B-8D66
TEST(DspConstants, SpiBootTimingMatchesTheDataSheet)
{
    EXPECT_EQ(dsp::kResetLowMs, dsp::test::kResetLowWaitMs);
    EXPECT_EQ(dsp::kPllLockWaitMs, dsp::test::kLockWaitMs);
    EXPECT_EQ(dsp::kSpiToggleWrites, dsp::test::kToggleWrites);
}
