// uses-cert: stamp-file GOLD C300-87B5-EE54-A217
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

// uses-cert: stamp GOLD EA06-26CE-EDCF-31AD
struct AdcRig {
    // uses-cert: stamp GOLD 9ABC-1EF1-6FFC-D98D
    void codes(std::uint8_t code)
    {
        bus.setByte(power::kRegBatteryAdc, code);
        bus.setByte(power::kRegSystemAdc, code);
        bus.setByte(power::kRegInputAdc, code);
        bus.setByte(power::kRegCurrentAdc, code);
    }

    // uses-cert: stamp GOLD 0270-530F-F30E-4EF0
    power::ChargerMeasurements measured()
    {
        return charger.adc().measurements().value().value();
    }

    power_test::RecordingI2cBus bus;
    power::Bq25896 charger{bus};
};

}  // namespace

// uses-cert: stamp GOLD 65A3-9A20-61B3-7897
TEST(Bq25896Conversion, SetsConvStartAndKeepsTheOtherBits)
{
    AdcRig rig;
    ASSERT_TRUE(rig.charger.adc().startConversion());
    EXPECT_EQ(rig.bus.byteAt(power::kRegAdcControl),
              power_test::kAdcControlStartedByte);
    ASSERT_EQ(rig.bus.writes().size(), 1U);
}

// uses-cert: stamp GOLD 3EA2-8808-7B3F-1AB2
TEST(Bq25896Conversion, ClearsConvRate)
{
    AdcRig rig;
    rig.bus.setByte(power::kRegAdcControl,
                    power_test::kAdcControlContinuousByte);
    ASSERT_TRUE(rig.charger.adc().startConversion());
    EXPECT_EQ(rig.bus.byteAt(power::kRegAdcControl),
              power_test::kAdcControlSingleByte);
}

// uses-cert: stamp GOLD 6921-5645-9F5C-58B6
TEST(Bq25896Conversion, AForeignChipGetsNoWrite)
{
    AdcRig rig;
    rig.bus.setByte(power::kRegPartInfo, power_test::kLowPartByte);
    const auto started = rig.charger.adc().startConversion();
    ASSERT_FALSE(started);
    EXPECT_EQ(started.error(), PlatformError::WrongDevice);
    EXPECT_TRUE(rig.bus.writes().empty());
}

// uses-cert: stamp GOLD 4F7D-9C2E-172A-42A7
TEST(Bq25896Conversion, ReportsAStartThatDoesNotStick)
{
    AdcRig rig;
    rig.bus.inject({.stuckWrite = power::kRegAdcControl});
    const auto started = rig.charger.adc().startConversion();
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

// uses-cert: stamp GOLD 88D8-F8F4-7F91-94BE
TEST(Bq25896Conversion, GivesNothingWhileTheConversionRuns)
{
    AdcRig rig;
    rig.codes(power_test::kCodeMax);
    ASSERT_TRUE(rig.charger.adc().startConversion());
    const auto values = rig.charger.adc().measurements();
    ASSERT_TRUE(values);
    EXPECT_FALSE(values->has_value());
}

// uses-cert: stamp GOLD 6E32-9D79-4CBE-D48F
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

// uses-cert: stamp GOLD 4D0A-EA56-D9D6-0278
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
