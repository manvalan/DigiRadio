// uses-cert: stamp-file GOLD 9236-CD4E-CC28-6E36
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

// uses-cert: stamp GOLD D915-54AE-825A-FDD8
TEST(Bq25896Registers, SysMinCodeFillsItsMaskOnly)
{
    EXPECT_EQ(power::kSafeSysMinCode << power::kSysMinShift,
              power::kSysMinMask.value());
}

// uses-cert: stamp GOLD 0785-B076-37A3-E0CF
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
