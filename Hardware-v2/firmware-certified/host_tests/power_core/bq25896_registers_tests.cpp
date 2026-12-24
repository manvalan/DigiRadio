// uses-cert: stamp-file GOLD 7996-71AF-405F-FDDF
/// @file
/// Host tests of the BQ25896 register values.

#include <gtest/gtest.h>

#include "power/bq25896_registers.hpp"
#include "power_core_test_constants.hpp"

// uses-cert: stamp GOLD 4666-4F1E-D514-EA80
TEST(Bq25896Registers, MaxChargeIsSixteenSteps)
{
    EXPECT_EQ(power::kMaxCharge.value() / power::kIchgStep.value(),
              power_test::kExpectedMaxChargeCode);
}

// uses-cert: stamp GOLD 0BF7-A7B2-9421-BD7E
TEST(Bq25896Registers, SafeSysMinIsCodeSeven)
{
    EXPECT_EQ((power::kSafeSysMin - power::kSysMinBase).value() /
                  power::kSysMinStep.value(),
              power_test::kExpectedSysMinCode);
    EXPECT_EQ(power::kSafeSysMinCode, power_test::kExpectedSysMinCode);
}

// uses-cert: stamp GOLD 8E52-2946-E5CC-AA6A
TEST(Bq25896Registers, SysMinCodeFillsItsMaskOnly)
{
    EXPECT_EQ(power::kSafeSysMinCode << power::kSysMinShift,
              power::kSysMinMask.value());
}

// uses-cert: stamp GOLD 26BF-E2B4-DB36-8598
TEST(Bq25896Registers, MasksStayClearOfNeighbourFields)
{
    EXPECT_EQ(power::kIchgMask.value() & power::kEnPumpxMask.value(), 0);
    EXPECT_EQ(power::kWatchdogMask.value() &
                  (power::kTermEnMask.value() |
                   power::kTimerFieldsMask.value()),
              0);
    EXPECT_EQ(power::kSysMinMask.value() &
                  (power::kChargeConfigMask.value() |
                   power::kMinVbatMask.value()),
              0);
}
