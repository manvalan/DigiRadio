// uses-cert: stamp-file GOLD 6B6E-9A64-5376-C901
/// @file
/// Host tests of the BQ25896 register values.

#include <gtest/gtest.h>

#include "power/bq25896_registers.hpp"
#include "power_core_test_constants.hpp"

// uses-cert: stamp GOLD 2C29-38ED-2540-FB31
TEST(Bq25896Registers, MaxChargeIsSixteenSteps)
{
    EXPECT_EQ(power::kMaxChargeMa / power::kIchgStepMa,
              power_test::kExpectedMaxChargeCode);
}

// uses-cert: stamp GOLD 198E-EDED-E6F2-8410
TEST(Bq25896Registers, SafeSysMinIsCodeSeven)
{
    EXPECT_EQ((power::kSafeSysMinMv - power::kSysMinBaseMv) /
                  power::kSysMinStepMv,
              power_test::kExpectedSysMinCode);
    EXPECT_EQ(power::kSafeSysMinCode, power_test::kExpectedSysMinCode);
}

// uses-cert: stamp GOLD 3431-49CA-8C11-CE41
TEST(Bq25896Registers, SysMinCodeFillsItsMaskOnly)
{
    EXPECT_EQ(power::kSafeSysMinCode << power::kSysMinShift,
              power::kSysMinMask);
}

// uses-cert: stamp GOLD D301-2067-86EE-ADAA
TEST(Bq25896Registers, MasksStayClearOfNeighbourFields)
{
    EXPECT_EQ(power::kIchgMask & power::kEnPumpxMask, 0);
    EXPECT_EQ(power::kWatchdogMask &
                  (power::kTermEnMask | power::kTimerFieldsMask),
              0);
    EXPECT_EQ(power::kSysMinMask &
                  (power::kChargeConfigMask | power::kMinVbatMask),
              0);
}
