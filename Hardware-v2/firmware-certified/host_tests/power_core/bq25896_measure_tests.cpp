// uses-cert: stamp-file GOLD 09F2-1A6B-2E0B-A2EB
/// @file
/// Host tests of the single ADC conversion of the BQ25896.

#include <gtest/gtest.h>

#include "measurement_test_constants.hpp"
#include "power_core_test_constants.hpp"
#include "power/bq25896.hpp"
#include "power/bq25896_registers.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using platform::PlatformError;
using power::VbusPresence;

// uses-cert: stamp GOLD 3B7C-1C1D-37AE-D716
struct AdcRig {
    // uses-cert: stamp GOLD 2CC8-43E9-173B-3EB9
    void codes(std::uint8_t code)
    {
        bus.setByte(power::kRegBatteryAdc, code);
        bus.setByte(power::kRegSystemAdc, code);
        bus.setByte(power::kRegInputAdc, code);
        bus.setByte(power::kRegCurrentAdc, code);
    }

    // uses-cert: stamp GOLD 59CD-7BB0-DF17-3A2B
    power::ChargerMeasurements measured()
    {
        return charger.adc().measurements().value().value();
    }

    power_test::RecordingI2cBus bus;
    power::Bq25896 charger{bus};
};

}  // namespace

// uses-cert: stamp GOLD D886-9D3D-2B91-4454
TEST(Bq25896Conversion, SetsConvStartAndKeepsTheOtherBits)
{
    AdcRig rig;
    ASSERT_TRUE(rig.charger.adc().startConversion());
    EXPECT_EQ(rig.bus.byteAt(power::kRegAdcControl),
              power_test::kAdcControlStartedByte);
    ASSERT_EQ(rig.bus.writes().size(), 1U);
}

// uses-cert: stamp GOLD 4CF4-1EEA-E948-A160
TEST(Bq25896Conversion, ClearsConvRate)
{
    AdcRig rig;
    rig.bus.setByte(power::kRegAdcControl,
                    power_test::kAdcControlContinuousByte);
    ASSERT_TRUE(rig.charger.adc().startConversion());
    EXPECT_EQ(rig.bus.byteAt(power::kRegAdcControl),
              power_test::kAdcControlSingleByte);
}

// uses-cert: stamp GOLD 2C9B-68B4-C579-3729
TEST(Bq25896Conversion, AForeignChipGetsNoWrite)
{
    AdcRig rig;
    rig.bus.setByte(power::kRegPartInfo, power_test::kLowPartByte);
    const auto started = rig.charger.adc().startConversion();
    ASSERT_FALSE(started);
    EXPECT_EQ(started.error(), PlatformError::WrongDevice);
    EXPECT_TRUE(rig.bus.writes().empty());
}

// uses-cert: stamp GOLD CD7E-41E0-0041-19FA
TEST(Bq25896Conversion, ReportsAStartThatDoesNotStick)
{
    AdcRig rig;
    rig.bus.setByte(power::kRegAdcControl,
                    power_test::kAdcControlContinuousByte);
    rig.bus.inject({.stuckWrite = power::kRegAdcControl});
    const auto started = rig.charger.adc().startConversion();
    ASSERT_FALSE(started);
    EXPECT_EQ(started.error(), PlatformError::Driver);
}

// uses-cert: stamp GOLD FE8E-8A2F-5440-80DD
TEST(Bq25896Conversion, AConversionThatEndedBeforeTheReadBackStarted)
{
    AdcRig rig;
    rig.bus.clearedAdcControlBits = power_test::kAdcControlConvStartMask;
    ASSERT_TRUE(rig.charger.adc().startConversion());
    EXPECT_EQ(rig.bus.byteAt(power::kRegAdcControl),
              power_test::kAdcControlResetByte);
    ASSERT_EQ(rig.bus.writes().size(), 1U);
    EXPECT_EQ(rig.bus.writes().front().value,
              power_test::kAdcControlStartedByte);
}

// uses-cert: stamp GOLD E093-16B2-7519-6DDA
TEST(Bq25896Conversion, ReportsAKeptBitThatIsLost)
{
    AdcRig rig;
    rig.bus.clearedAdcControlBits = power_test::kAdcControlKeptMask;
    const auto started = rig.charger.adc().startConversion();
    ASSERT_FALSE(started);
    EXPECT_EQ(started.error(), PlatformError::Driver);
}

// uses-cert: stamp GOLD 2587-69C6-08D4-0794
TEST(Bq25896Conversion, ScalesTheLowestCode)
{
    AdcRig rig;
    rig.codes(power_test::kCodeZero);
    const auto values = rig.measured();
    EXPECT_EQ(values.battery.value(), power_test::kVoltageAtZeroMv);
    EXPECT_EQ(values.system.value(), power_test::kVoltageAtZeroMv);
    EXPECT_EQ(values.input.value(), power_test::kInputAtZeroMv);
    EXPECT_EQ(values.charge.value(), 0);
}

// uses-cert: stamp GOLD B7A9-2DDF-31CF-7757
TEST(Bq25896Conversion, ScalesCodeOne)
{
    AdcRig rig;
    rig.codes(power_test::kCodeOne);
    const auto values = rig.measured();
    EXPECT_EQ(values.battery.value(), power_test::kVoltageAtOneMv);
    EXPECT_EQ(values.system.value(), power_test::kVoltageAtOneMv);
    EXPECT_EQ(values.input.value(), power_test::kInputAtOneMv);
    EXPECT_EQ(values.charge.value(), power_test::kCurrentAtOneMa);
}

// uses-cert: stamp GOLD 59E6-3E22-21B8-D20E
TEST(Bq25896Conversion, ScalesTheHighestCodeWithoutBitSeven)
{
    AdcRig rig;
    rig.codes(power_test::kCodeMaxAndFlag);
    const auto values = rig.measured();
    EXPECT_EQ(values.battery.value(), power_test::kVoltageAtMaxMv);
    EXPECT_EQ(values.system.value(), power_test::kVoltageAtMaxMv);
    EXPECT_EQ(values.input.value(), power_test::kInputAtMaxMv);
    EXPECT_EQ(values.charge.value(), power_test::kCurrentAtMaxMa);
}

// uses-cert: stamp GOLD DDBA-DDAE-4545-402E
TEST(Bq25896Conversion, DecodesEveryResultFromItsOwnRegister)
{
    AdcRig rig;
    rig.bus.setByte(power::kRegBatteryAdc, power_test::kBoardBatteryCode);
    rig.bus.setByte(power::kRegSystemAdc, power_test::kBoardSystemCode);
    rig.bus.setByte(power::kRegInputAdc, power_test::kUsbInputByte);
    rig.bus.setByte(power::kRegCurrentAdc, power_test::kUsbChargeCode);
    const auto values = rig.measured();
    EXPECT_EQ(values.battery.value(), power_test::kBoardBatteryMv);
    EXPECT_EQ(values.system.value(), power_test::kBoardSystemMv);
    EXPECT_EQ(values.input.value(), power_test::kUsbInputMv);
    EXPECT_EQ(values.charge.value(), power_test::kUsbChargeMa);
}

// uses-cert: stamp GOLD 1D24-3344-124D-958F
TEST(Bq25896Conversion, GivesNothingWhileTheConversionRuns)
{
    AdcRig rig;
    rig.codes(power_test::kCodeMax);
    ASSERT_TRUE(rig.charger.adc().startConversion());
    const auto values = rig.charger.adc().measurements();
    ASSERT_TRUE(values);
    EXPECT_FALSE(values->has_value());
}

// uses-cert: stamp GOLD AAE0-69A5-4E7F-BFF1
TEST(Bq25896Conversion, ReportsABusErrorOfAnyMeasurement)
{
    for (const auto reg :
         {power::kRegAdcControl, power::kRegBatteryAdc,
          power::kRegSystemAdc, power::kRegInputAdc,
          power::kRegCurrentAdc}) {
        AdcRig rig;
        rig.codes(power_test::kCodeOne);
        rig.bus.inject({.refusedRead = reg});
        const auto values = rig.charger.adc().measurements();
        ASSERT_FALSE(values);
        EXPECT_EQ(values.error(), PlatformError::Nack);
    }
}

// uses-cert: stamp GOLD 0D88-CE0C-F103-729F
TEST(Bq25896Conversion, TellsVbusFromVbusGd)
{
    AdcRig rig;
    rig.bus.setByte(power::kRegInputAdc, power_test::kCodeMax);
    EXPECT_EQ(rig.charger.adc().vbus().value(), VbusPresence::Absent);
    rig.bus.setByte(power::kRegInputAdc, power_test::kUsbInputByte);
    EXPECT_EQ(rig.charger.adc().vbus().value(), VbusPresence::Present);
    rig.bus.inject({.refusedRead = power::kRegInputAdc});
    EXPECT_FALSE(rig.charger.adc().vbus());
}
