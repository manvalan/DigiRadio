// uses-cert: stamp-file GOLD 04CA-CCD4-F11A-5E90
/// @file
/// Host tests of the single ADC conversion of the BQ25896.

#include <gtest/gtest.h>

#include "measurement_test_constants.hpp"
#include "power/bq25896.hpp"
#include "power/bq25896_registers.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using platform::PlatformError;
using power::VbusPresence;

// uses-cert: stamp GOLD CE66-19F7-EB85-4C32
struct AdcRig {
    // uses-cert: stamp GOLD 9ABC-1EF1-6FFC-D98D
    void codes(std::uint8_t code)
    {
        bus.setByte(power::kRegBatteryAdc, code);
        bus.setByte(power::kRegSystemAdc, code);
        bus.setByte(power::kRegInputAdc, code);
        bus.setByte(power::kRegCurrentAdc, code);
    }

    // uses-cert: stamp GOLD 7AA6-8EA9-6F43-2613
    power::ChargerMeasurements measured()
    {
        return charger.measurements().value().value();
    }

    power_test::RecordingI2cBus bus;
    power::Bq25896 charger{bus};
};

}  // namespace

// uses-cert: stamp GOLD 7152-0815-8E2E-51DC
TEST(Bq25896Conversion, SetsConvStartAndKeepsTheOtherBits)
{
    AdcRig rig;
    ASSERT_TRUE(rig.charger.startConversion());
    EXPECT_EQ(rig.bus.byteAt(power::kRegAdcControl),
              power_test::kAdcControlStartedByte);
    ASSERT_EQ(rig.bus.writes().size(), 1U);
}

// uses-cert: stamp GOLD 6DF2-5C00-7D08-1DC4
TEST(Bq25896Conversion, ClearsConvRate)
{
    AdcRig rig;
    rig.bus.setByte(power::kRegAdcControl,
                    power_test::kAdcControlContinuousByte);
    ASSERT_TRUE(rig.charger.startConversion());
    EXPECT_EQ(rig.bus.byteAt(power::kRegAdcControl),
              power_test::kAdcControlSingleByte);
}

// uses-cert: stamp GOLD 60DA-4E5C-31F1-3C9C
TEST(Bq25896Conversion, ReportsAStartThatDoesNotStick)
{
    AdcRig rig;
    rig.bus.inject({.stuckWrite = power::kRegAdcControl});
    const auto started = rig.charger.startConversion();
    ASSERT_FALSE(started);
    EXPECT_EQ(started.error(), PlatformError::Driver);
}

// uses-cert: stamp GOLD BB83-05C1-896B-BDF8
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

// uses-cert: stamp GOLD 93AF-9AF6-6C40-B420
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

// uses-cert: stamp GOLD 2C71-E157-7A58-0984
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

// uses-cert: stamp GOLD 7CF0-3D67-E247-6E80
TEST(Bq25896Conversion, GivesNothingWhileTheConversionRuns)
{
    AdcRig rig;
    rig.codes(power_test::kCodeMax);
    ASSERT_TRUE(rig.charger.startConversion());
    const auto values = rig.charger.measurements();
    ASSERT_TRUE(values);
    EXPECT_FALSE(values->has_value());
}

// uses-cert: stamp GOLD 69D9-6F47-34F3-BADF
TEST(Bq25896Conversion, ReportsABusErrorOfAnyMeasurement)
{
    for (const auto reg :
         {power::kRegAdcControl, power::kRegBatteryAdc,
          power::kRegSystemAdc, power::kRegInputAdc,
          power::kRegCurrentAdc}) {
        AdcRig rig;
        rig.codes(power_test::kCodeOne);
        rig.bus.inject({.refusedRead = reg});
        const auto values = rig.charger.measurements();
        ASSERT_FALSE(values);
        EXPECT_EQ(values.error(), PlatformError::Nack);
    }
}

// uses-cert: stamp GOLD BBC1-1F56-3680-CB73
TEST(Bq25896Conversion, TellsVbusFromVbusGd)
{
    AdcRig rig;
    rig.bus.setByte(power::kRegInputAdc, power_test::kCodeMax);
    EXPECT_EQ(rig.charger.vbus().value(), VbusPresence::Absent);
    rig.bus.setByte(power::kRegInputAdc, power_test::kUsbInputByte);
    EXPECT_EQ(rig.charger.vbus().value(), VbusPresence::Present);
    rig.bus.inject({.refusedRead = power::kRegInputAdc});
    EXPECT_FALSE(rig.charger.vbus());
}
