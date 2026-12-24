// uses-cert: stamp-file GOLD 3483-8DB9-6CA0-9026
/// @file
/// Host tests of the MAX17048 setup, alert clearing, rate and of the time
/// left that the rate gives.

#include <gtest/gtest.h>

#include <climits>

#include "battery_management_test_constants.hpp"
#include "platform/board_constants.hpp"
#include "power/battery_runtime.hpp"
#include "power/gauge_constants.hpp"
#include "power/gauge_keeper.hpp"
#include "power/max17048.hpp"
#include "power/max17048_registers.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using power::GaugeRegister;
using power_test::RecordingI2cBus;

/// Sets a gauge register to a word, high byte first.
// uses-cert: stamp GOLD 5FCB-13EC-AE27-C51E
void setWord(RecordingI2cBus& bus, GaugeRegister reg, std::uint16_t word)
{
    bus.setBytes(platform::kAddrMax17048, reg.value(),
                 {static_cast<std::uint8_t>(word >> CHAR_BIT),
                  static_cast<std::uint8_t>(word)});
}

/// Word that a gauge register holds now, read past the recording.
// uses-cert: stamp GOLD 4387-4B17-604A-17C5
std::uint16_t wordAt(platform::II2cBus& bus, GaugeRegister reg)
{
    const std::uint8_t request[] = {reg.value()};
    std::uint8_t reply[] = {0, 0};
    (void)bus.writeRead(platform::I2cExchange{
        platform::kAddrMax17048, request, reply,
        platform::kI2cDefaultTimeout});
    return static_cast<std::uint16_t>((reply[0] << CHAR_BIT) | reply[1]);
}

/// Gives the bus a gauge as it starts after a power-on reset.
// uses-cert: stamp GOLD D52A-C9DC-54EA-B399
void addResetGauge(RecordingI2cBus& bus)
{
    bus.setBytes(platform::kAddrMax17048, power::kRegVersion.value(),
                 {power_test::kVersionHighByte,
                  power_test::kVersionLowByte});
    bus.setBytes(platform::kAddrMax17048, power::kRegVcell.value(),
                 {power_test::kVcellHighByte, power_test::kVcellLowByte});
    bus.setBytes(platform::kAddrMax17048, power::kRegSoc.value(),
                 {power_test::kSocHighByte, power_test::kSocLowByte});
    setWord(bus, power::kRegConfig, power_test::kResetConfigWord);
    setWord(bus, power::kRegVoltageAlert,
            power_test::kResetVoltageAlertWord);
    setWord(bus, power::kRegReset, power_test::kResetResetWord);
    setWord(bus, power::kRegGaugeStatus, power_test::kResetIndicatorWord);
    setWord(bus, power::kRegChargeRate, power_test::kFallingRateWord);
}

/// A level at 50 % with the rate, as the keeper reports it.
// uses-cert: stamp GOLD 9E0D-8F7D-4C1A-F2E1
power::BatteryLevel levelWithRate(std::optional<power::ChargeRate> rate)
{
    power::BatteryLevel level{power_test::kSomeCellVoltage,
                              power::StateOfCharge{power_test::kHalfCharge}};
    level.service.rate = rate;
    return level;
}

// uses-cert: stamp GOLD C6F7-97DD-2DC2-3E95
TEST(GaugeSetup, ConfigureWritesTheBoardWords)
{
    RecordingI2cBus bus;
    addResetGauge(bus);
    power::Max17048 gauge{bus};
    ASSERT_TRUE(gauge.configure().has_value());
    EXPECT_EQ(wordAt(bus, power::kRegConfig),
              power_test::kExpectedConfigWord);
    EXPECT_EQ(wordAt(bus, power::kRegVoltageAlert),
              power_test::kExpectedVoltageAlertWord);
    EXPECT_EQ(wordAt(bus, power::kRegReset),
              power_test::kExpectedResetWord);
    EXPECT_EQ(wordAt(bus, power::kRegGaugeStatus), 0);
}

// uses-cert: stamp GOLD 8A7F-E063-22DF-743C
TEST(GaugeSetup, AMissingGaugeTakesNoWrites)
{
    RecordingI2cBus bus;
    power::Max17048 gauge{bus};
    EXPECT_FALSE(gauge.configure().has_value());
    EXPECT_TRUE(bus.writes().empty());
}

// uses-cert: stamp GOLD F998-56DC-93BE-D94A
TEST(GaugeSetup, ClearsTheStatusBeforeTheAlertPin)
{
    RecordingI2cBus bus;
    addResetGauge(bus);
    setWord(bus, power::kRegGaugeStatus, power_test::kAlertsWord);
    setWord(bus, power::kRegConfig, power_test::kAlertedConfigWord);
    power::Max17048 gauge{bus};
    const auto found = gauge.flags();
    ASSERT_TRUE(found.has_value());
    ASSERT_TRUE(found->pending());
    ASSERT_TRUE(gauge.clearAlerts(*found).has_value());
    ASSERT_EQ(bus.writes().size(), 2U);
    EXPECT_EQ(bus.writes().front().reg.value(),
              power::kRegGaugeStatus.value());
    EXPECT_EQ(bus.writes().back().reg.value(), power::kRegConfig.value());
    EXPECT_EQ(wordAt(bus, power::kRegGaugeStatus), 0);
    EXPECT_EQ(wordAt(bus, power::kRegConfig),
              power_test::kExpectedConfigWord);
}

// uses-cert: stamp GOLD 6D4F-B733-9EA1-0F4D
TEST(GaugeSetup, ReadsANegativeRate)
{
    RecordingI2cBus bus;
    addResetGauge(bus);
    power::Max17048 gauge{bus};
    const auto rate = gauge.rate();
    ASSERT_TRUE(rate.has_value());
    EXPECT_EQ(rate->value(), power_test::kFallingRateSteps);
}

// uses-cert: stamp GOLD 6DB8-7B9E-303D-6AD5
TEST(GaugeKeeper, ConfiguresAGaugeThatWasReset)
{
    RecordingI2cBus bus;
    addResetGauge(bus);
    power::Max17048 gauge{bus};
    power::GaugeKeeper keeper{gauge};
    keeper.service();
    EXPECT_EQ(keeper.last().setup, power::GaugeSetup::Configured);
    EXPECT_EQ(wordAt(bus, power::kRegConfig),
              power_test::kExpectedConfigWord);
    ASSERT_TRUE(keeper.last().rate.has_value());
}

// uses-cert: stamp GOLD D2CD-64C0-762C-49FC
TEST(GaugeKeeper, LeavesAConfiguredGaugeAlone)
{
    RecordingI2cBus bus;
    addResetGauge(bus);
    power::Max17048 gauge{bus};
    power::GaugeKeeper keeper{gauge};
    keeper.service();
    const std::size_t written = bus.writes().size();
    keeper.service();
    EXPECT_EQ(bus.writes().size(), written);
}

// uses-cert: stamp GOLD 15D0-26DF-AE55-E11D
TEST(GaugeKeeper, ConfiguresAgainAfterAReset)
{
    RecordingI2cBus bus;
    addResetGauge(bus);
    power::Max17048 gauge{bus};
    power::GaugeKeeper keeper{gauge};
    keeper.service();
    setWord(bus, power::kRegGaugeStatus, power_test::kResetIndicatorWord);
    setWord(bus, power::kRegConfig, power_test::kResetConfigWord);
    keeper.service();
    EXPECT_EQ(wordAt(bus, power::kRegConfig),
              power_test::kExpectedConfigWord);
    EXPECT_EQ(wordAt(bus, power::kRegGaugeStatus), 0);
}

// uses-cert: stamp GOLD 0949-7248-1B01-36ED
TEST(GaugeKeeper, ReportsASetupThatDoesNotTake)
{
    RecordingI2cBus bus;
    addResetGauge(bus);
    bus.inject({.refusedWrite = power::ChargerRegister{
                    power::kRegVoltageAlert.value()}});
    power::Max17048 gauge{bus};
    power::GaugeKeeper keeper{gauge};
    keeper.service();
    EXPECT_EQ(keeper.last().setup, power::GaugeSetup::Failed);
    keeper.forget();
    EXPECT_FALSE(keeper.last().flags.has_value());
}

// uses-cert: stamp GOLD 6456-610A-8E32-758A
TEST(GaugeKeeper, RetriesARefusedSetupOnlyAfterTheRest)
{
    RecordingI2cBus bus;
    addResetGauge(bus);
    bus.inject({.refusedWrite = power::ChargerRegister{
                    power::kRegVoltageAlert.value()}});
    power::Max17048 gauge{bus};
    power::GaugeKeeper keeper{gauge};
    keeper.service();
    const std::size_t written = bus.writes().size();
    keeper.service();
    EXPECT_EQ(bus.writes().size(), written);
    for (std::uint32_t round = 0; round < power::kGaugeRestRounds; ++round) {
        keeper.service();
    }
    EXPECT_GT(bus.writes().size(), written);
}

// uses-cert: stamp GOLD F106-0CA3-3DA0-E8BD
TEST(GaugeKeeper, ClearsAlertsThatKeepComingOncePerRest)
{
    RecordingI2cBus bus;
    addResetGauge(bus);
    power::Max17048 gauge{bus};
    power::GaugeKeeper keeper{gauge};
    keeper.service();
    std::size_t clears = 0;
    for (std::uint32_t round = 0; round <= power::kGaugeRestRounds;
         ++round) {
        setWord(bus, power::kRegGaugeStatus, power_test::kAlertsWord);
        const std::size_t before = bus.writes().size();
        keeper.service();
        clears += bus.writes().size() > before ? 1 : 0;
    }
    EXPECT_EQ(clears, 1U);
}

// uses-cert: stamp GOLD 43FC-A5C4-7785-2C63
TEST(BatteryRuntime, TimeToEmptyWhileDischarging)
{
    const auto left = power::batteryRuntime(
        levelWithRate(power::ChargeRate{-power_test::kBriskRateSteps}),
        power::VbusPresence::Absent);
    ASSERT_TRUE(left.has_value());
    EXPECT_EQ(left->kind, power::RuntimeKind::ToEmpty);
    EXPECT_EQ(left->left.value(), power_test::kHalfToEmptySeconds);
}

// uses-cert: stamp GOLD 6B4B-E5A0-E914-2E3A
TEST(BatteryRuntime, TimeToFullWhileCharging)
{
    const auto left = power::batteryRuntime(
        levelWithRate(power::ChargeRate{power_test::kBriskRateSteps}),
        power::VbusPresence::Present);
    ASSERT_TRUE(left.has_value());
    EXPECT_EQ(left->kind, power::RuntimeKind::ToFull);
    EXPECT_EQ(left->left.value(), power_test::kHalfToFullSeconds);
}

// uses-cert: stamp GOLD C30F-FD69-AAA3-F42A
TEST(BatteryRuntime, NoEstimateForASmallRate)
{
    EXPECT_FALSE(power::batteryRuntime(
        levelWithRate(power::ChargeRate{power_test::kTinyRateSteps}),
        power::VbusPresence::Present).has_value());
}

// uses-cert: stamp GOLD B6CF-00A7-A963-C889
TEST(BatteryRuntime, NoEstimateAgainstTheInputOrWithoutAGauge)
{
    EXPECT_FALSE(power::batteryRuntime(
        levelWithRate(power::ChargeRate{-power_test::kBriskRateSteps}),
        power::VbusPresence::Present).has_value());
    EXPECT_FALSE(power::batteryRuntime(levelWithRate(std::nullopt),
                                       power::VbusPresence::Absent)
                     .has_value());
}

}  // namespace
