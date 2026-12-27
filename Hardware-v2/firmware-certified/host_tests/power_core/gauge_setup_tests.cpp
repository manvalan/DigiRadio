// uses-cert: stamp-file GOLD 6C55-9B90-1D10-C0AD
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
#include "power/power_thresholds_constants.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using power::GaugeRegister;
using power_test::RecordingI2cBus;

/// Sets a gauge register to a word, high byte first.
// uses-cert: stamp GOLD 3E62-8B7B-48FF-A4C7
void setWord(RecordingI2cBus& bus, GaugeRegister reg, std::uint16_t word)
{
    bus.setBytes(platform::kAddrMax17048, reg.value(),
                 {static_cast<std::uint8_t>(word >> CHAR_BIT),
                  static_cast<std::uint8_t>(word)});
}

/// Word that a gauge register holds now, read past the recording.
// uses-cert: stamp GOLD 9E78-82BD-DCD1-8FE4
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
// uses-cert: stamp GOLD 49DA-8676-2753-115E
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
    setWord(bus, power::kRegHibernate, power_test::kResetHibernateWord);
    setWord(bus, power::kRegGaugeStatus, power_test::kResetIndicatorWord);
    setWord(bus, power::kRegChargeRate, power_test::kFallingRateWord);
}

/// A level at 50 % with the rate, as the keeper reports it.
// uses-cert: stamp GOLD D404-891E-DC42-F96E
power::BatteryLevel levelWithRate(std::optional<power::ChargeRate> rate)
{
    power::BatteryLevel level{power_test::kSomeCellVoltage,
                              power::StateOfCharge{power_test::kHalfCharge}};
    level.service.rate = rate;
    return level;
}

// uses-cert: stamp GOLD 42A0-823D-5FB1-8AD3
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
    EXPECT_EQ(wordAt(bus, power::kRegHibernate),
              power_test::kExpectedHibernateWord);
    EXPECT_EQ(wordAt(bus, power::kRegGaugeStatus), 0);
}

// uses-cert: stamp GOLD 022B-BFD6-CB36-6264
TEST(GaugeSetup, VoltageAlertMinimumIsTheCutVoltage)
{
    // The sleep of the long press relies on ALRT for the cut voltage
    // (tasto-lungo-sonno.md, condition 2): VALRT.MIN on the bus must stay
    // kCutCell, whatever word the setup is given.
    RecordingI2cBus bus;
    addResetGauge(bus);
    power::Max17048 gauge{bus};
    ASSERT_TRUE(gauge.configure().has_value());
    const int minimumSteps =
        wordAt(bus, power::kRegVoltageAlert) >> power::kGaugeHighByteShift;
    EXPECT_EQ(minimumSteps * power::kVoltageAlertStepMv,
              power::kCutCell.value());
}

// uses-cert: stamp GOLD 744D-3D04-34E5-8F9B
TEST(GaugeSetup, AMissingGaugeTakesNoWrites)
{
    RecordingI2cBus bus;
    power::Max17048 gauge{bus};
    EXPECT_FALSE(gauge.configure().has_value());
    EXPECT_TRUE(bus.writes().empty());
}

// uses-cert: stamp GOLD D898-871F-82CC-107C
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

// uses-cert: stamp GOLD 9D44-4231-BA6D-D9D0
TEST(GaugeSetup, ReadsANegativeRate)
{
    RecordingI2cBus bus;
    addResetGauge(bus);
    power::Max17048 gauge{bus};
    const auto rate = gauge.rate();
    ASSERT_TRUE(rate.has_value());
    EXPECT_EQ(rate->value(), power_test::kFallingRateSteps);
}

// uses-cert: stamp GOLD 8557-66B6-779D-AD99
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

// uses-cert: stamp GOLD 5872-AA5A-3E70-9756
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

// uses-cert: stamp GOLD D3A0-DF91-0C7E-ADB1
TEST(GaugeKeeper, ConfiguresAgainAfterAReset)
{
    RecordingI2cBus bus;
    addResetGauge(bus);
    power::Max17048 gauge{bus};
    power::GaugeKeeper keeper{gauge};
    keeper.service();
    setWord(bus, power::kRegGaugeStatus, power_test::kResetIndicatorWord);
    setWord(bus, power::kRegConfig, power_test::kResetConfigWord);
    setWord(bus, power::kRegHibernate, power_test::kResetHibernateWord);
    keeper.service();
    EXPECT_EQ(wordAt(bus, power::kRegConfig),
              power_test::kExpectedConfigWord);
    EXPECT_EQ(wordAt(bus, power::kRegHibernate),
              power_test::kExpectedHibernateWord);
    EXPECT_EQ(wordAt(bus, power::kRegGaugeStatus), 0);
}

// uses-cert: stamp GOLD E171-DA60-7972-6D61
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

// uses-cert: stamp GOLD ADDE-94F6-5E55-8EFE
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

// uses-cert: stamp GOLD 207A-582A-DA46-6214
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

/// Setup of a reset gauge on a bus with these faults, as the keeper says.
// uses-cert: stamp GOLD 21EC-2B12-732F-F9CB
power::GaugeSetup setupUnder(const power_test::BusFaults& faults)
{
    RecordingI2cBus bus;
    addResetGauge(bus);
    bus.inject(faults);
    power::Max17048 gauge{bus};
    power::GaugeKeeper keeper{gauge};
    keeper.service();
    return keeper.last().setup;
}

/// HIBRT as the register that a fault of the recording bus names.
constexpr power::ChargerRegister kFaultedHibernate{
    power::kRegHibernate.value()};

// uses-cert: stamp GOLD 6C77-9CE6-7322-3DA7
TEST(GaugeHibernate, AWriteThatDoesNotStickFailsTheSetup)
{
    EXPECT_EQ(setupUnder({.stuckWrite = kFaultedHibernate}),
              power::GaugeSetup::Failed);
}

// uses-cert: stamp GOLD 1E81-F18F-3EC3-0437
TEST(GaugeHibernate, ARefusedWriteFailsTheSetup)
{
    EXPECT_EQ(setupUnder({.refusedWrite = kFaultedHibernate}),
              power::GaugeSetup::Failed);
}

// uses-cert: stamp GOLD 449D-7DF0-1BF6-34E6
TEST(GaugeHibernate, ARefusedReadBackFailsTheSetup)
{
    EXPECT_EQ(setupUnder({.refusedRead = kFaultedHibernate}),
              power::GaugeSetup::Failed);
}

// uses-cert: stamp GOLD CB87-9762-941A-CFE8
TEST(GaugeHibernate, MonitoringRoundsWriteNothing)
{
    RecordingI2cBus bus;
    addResetGauge(bus);
    power::Max17048 gauge{bus};
    power::GaugeKeeper keeper{gauge};
    keeper.service();
    const std::size_t written = bus.writes().size();
    for (std::uint32_t round = 0; round <= power::kGaugeRestRounds;
         ++round) {
        keeper.service();
    }
    EXPECT_EQ(bus.writes().size(), written);
}

// uses-cert: stamp GOLD 3A3F-0DB0-E0BA-C007
TEST(BatteryRuntime, TimeToEmptyWhileDischarging)
{
    const auto left = power::batteryRuntime(
        levelWithRate(power::ChargeRate{-power_test::kBriskRateSteps}),
        power::VbusPresence::Absent);
    ASSERT_TRUE(left.has_value());
    EXPECT_EQ(left->kind, power::RuntimeKind::ToEmpty);
    EXPECT_EQ(left->left.value(), power_test::kHalfToEmptySeconds);
}

// uses-cert: stamp GOLD 240B-14A9-2803-C6CE
TEST(BatteryRuntime, TimeToFullWhileCharging)
{
    const auto left = power::batteryRuntime(
        levelWithRate(power::ChargeRate{power_test::kBriskRateSteps}),
        power::VbusPresence::Present);
    ASSERT_TRUE(left.has_value());
    EXPECT_EQ(left->kind, power::RuntimeKind::ToFull);
    EXPECT_EQ(left->left.value(), power_test::kHalfToFullSeconds);
}

// uses-cert: stamp GOLD 54AF-1D7B-8E55-9BB3
TEST(BatteryRuntime, NoEstimateForASmallRate)
{
    EXPECT_FALSE(power::batteryRuntime(
        levelWithRate(power::ChargeRate{power_test::kTinyRateSteps}),
        power::VbusPresence::Present).has_value());
}

// uses-cert: stamp GOLD 2CCE-D4B5-4A3A-183A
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
