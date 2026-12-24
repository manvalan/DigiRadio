// uses-cert: stamp-file GOLD 5C10-1495-CB86-4BDA
/// @file
/// Host tests of the charge voltage limit: REG06 is written, kept, read
/// back, and never follows CHG_CONFIG on.

#include <algorithm>

#include <gtest/gtest.h>

#include "battery_management_test_constants.hpp"
#include "fake_battery_fitment.hpp"
#include "power/bq25896_registers.hpp"
#include "power/charge_keeper.hpp"
#include "power_chapter_test_constants.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using platform::PlatformError;
using power::ChargeHoldReason;
using power_test::kStart;

/// A keeper over a charger as the start-up leaves it, with a battery.
// uses-cert: stamp GOLD A1AE-7075-E8F0-CB77
struct VoltageRig {
    // uses-cert: stamp GOLD C569-E837-213B-C120
    VoltageRig()
    {
        fitment.value = power::BatteryFitted::Yes;
    }

    /// Runs the start-up and returns how it ended.
    // uses-cert: stamp GOLD B1BF-090C-394F-7263
    bool start()
    {
        return charger.configureSafeCharge(limit).has_value();
    }

    /// One round without faults.
    // uses-cert: stamp GOLD 577F-D9EC-69A6-5F32
    bool round()
    {
        return keeper.tick(power::FaultReading{}, kStart).has_value();
    }

    // uses-cert: stamp GOLD 3383-DD60-7069-4D5E
    [[nodiscard]] std::uint8_t voltageByte()
    {
        return bus.byteAt(power::kRegChargeVoltage);
    }

    // uses-cert: stamp GOLD 9A61-EA78-8CBB-E106
    [[nodiscard]] bool charging()
    {
        return (bus.byteAt(power::kRegPowerOnConfig) &
                power_test::kExpectedChargeEnableBit) != 0;
    }

    /// Puts REG06 and CHG_CONFIG back as a reset of the chip does.
    // uses-cert: stamp GOLD AD14-75E5-12FC-0794
    void resetChip()
    {
        bus.setByte(power::kRegChargeVoltage,
                    power_test::kResetVoltageByte);
        bus.setByte(power::kRegPowerOnConfig, power_test::kResetConfigByte);
    }

    power::ChargeLimit limit{
        *power::ChargeLimit::make(power::kMaxCharge)};
    power_test::RecordingI2cBus bus;
    power::Bq25896 charger{bus};
    power_test::FakeBatteryFitment fitment;
    power::ChargeKeeper keeper{
        {charger, fitment,
         power::ChargeSafety::fromBoot(power::StartupReport{}), limit}};
};

/// True when a write turns CHG_CONFIG on.
// uses-cert: stamp GOLD 6A81-AA31-89AD-A7DC
bool turnsChargeOn(const power_test::RegisterWrite& write)
{
    return write.reg == power::kRegPowerOnConfig &&
        (write.value & power_test::kExpectedChargeEnableBit) != 0;
}

/// True when the write sets REG03 with the charge off.
// uses-cert: stamp GOLD 2E98-30D2-9248-413A
bool turnsChargeOff(const power_test::RegisterWrite& write)
{
    return write.reg == power::kRegPowerOnConfig && !turnsChargeOn(write);
}

/// True when the writes from the given one on keep the order: REG03 with
/// the charge off, then REG06, and only then the charge on.
// uses-cert: stamp GOLD 44B5-D92D-2826-A002
bool offThenVoltageThenOn(
    const std::vector<power_test::RegisterWrite>& writes, std::size_t from)
{
    bool off = false;
    bool limited = false;
    for (std::size_t at = from; at < writes.size(); ++at) {
        const bool voltage = writes[at].reg == power::kRegChargeVoltage;
        if (voltage ? !off : (turnsChargeOn(writes[at]) && !limited)) {
            return false;
        }
        limited = limited || voltage;
        off = off || turnsChargeOff(writes[at]);
    }
    return limited;
}

}  // namespace

// uses-cert: stamp GOLD 1818-A553-1BFB-7CD2
TEST(ChargeVoltage, TheStartWritesTheLimitAndKeepsTheOtherBits)
{
    VoltageRig rig;
    ASSERT_TRUE(rig.start());
    EXPECT_EQ(rig.voltageByte(), power_test::kSafeVoltageByte);
    rig.bus.setByte(power::kRegChargeVoltage,
                    power_test::kRechargeVoltageByte);
    ASSERT_TRUE(rig.start());
    EXPECT_EQ(rig.voltageByte(), power_test::kSafeRechargeVoltageByte);
}

// uses-cert: stamp GOLD A65D-920B-432D-1B4B
TEST(ChargeVoltage, TheChargeGoesOnOnlyAfterTheLimit)
{
    VoltageRig rig;
    ASSERT_TRUE(rig.start());
    ASSERT_TRUE(rig.round());
    EXPECT_TRUE(rig.charging());
    EXPECT_TRUE(offThenVoltageThenOn(rig.bus.writes(), 0));
}

// uses-cert: stamp GOLD 0D86-101A-3D4B-623E
TEST(ChargeVoltage, AResetChipIsLimitedAgainWithTheChargeOffFirst)
{
    VoltageRig rig;
    ASSERT_TRUE(rig.start());
    ASSERT_TRUE(rig.round());
    rig.resetChip();
    const std::size_t before = rig.bus.writes().size();
    ASSERT_TRUE(rig.round());
    EXPECT_EQ(rig.voltageByte(), power_test::kSafeVoltageByte);
    EXPECT_TRUE(rig.charging());
    EXPECT_TRUE(offThenVoltageThenOn(rig.bus.writes(), before));
    EXPECT_EQ(rig.keeper.decision().reapplied.value(), 1U);
}

// uses-cert: stamp GOLD 2B8B-F29F-45E0-DB3F
TEST(ChargeVoltage, ALimitThatDoesNotStickNeverCharges)
{
    VoltageRig rig;
    rig.bus.inject({.stuckWrite = power::kRegChargeVoltage});
    const auto report = rig.charger.configureSafeCharge(rig.limit);
    ASSERT_FALSE(report.has_value());
    EXPECT_EQ(report.error(), PlatformError::Driver);
    EXPECT_FALSE(rig.charging());
    EXPECT_TRUE(std::ranges::none_of(rig.bus.writes(), turnsChargeOn));
}

// uses-cert: stamp GOLD 5D54-42EA-58D0-EF24
TEST(ChargeVoltage, ALimitLostForGoodFailsTheSessionSafety)
{
    VoltageRig rig;
    ASSERT_TRUE(rig.start());
    ASSERT_TRUE(rig.round());
    rig.resetChip();
    rig.bus.inject({.stuckWrite = power::kRegChargeVoltage});
    EXPECT_FALSE(rig.round());
    EXPECT_FALSE(rig.charging());
    EXPECT_EQ(rig.keeper.decision().reason, ChargeHoldReason::UnsafeSession);
    EXPECT_EQ(rig.keeper.decision().chargeLimit->value(),
              power_test::kResetLimitMv);
}

// uses-cert: stamp GOLD 9BCF-E920-2CAE-EE7F
TEST(ChargeVoltage, IsWrittenWithoutABatteryAndTheChargeStaysOff)
{
    VoltageRig rig;
    rig.fitment.value = power::BatteryFitted::No;
    ASSERT_TRUE(rig.start());
    ASSERT_TRUE(rig.round());
    EXPECT_EQ(rig.voltageByte(), power_test::kSafeVoltageByte);
    EXPECT_FALSE(rig.charging());
}

// uses-cert: stamp GOLD 9509-A28D-A884-6186
TEST(ChargeVoltage, TheDecisionCarriesTheLimitReadBack)
{
    VoltageRig rig;
    ASSERT_TRUE(rig.start());
    EXPECT_FALSE(rig.keeper.decision().chargeLimit.has_value());
    ASSERT_TRUE(rig.round());
    EXPECT_EQ(rig.keeper.decision().chargeLimit->value(),
              power_test::kExpectedLimitMv);
    rig.bus.inject({.refusedRead = power::kRegChargeVoltage});
    EXPECT_FALSE(rig.round());
    EXPECT_FALSE(rig.keeper.decision().chargeLimit.has_value());
}

// uses-cert: stamp GOLD E021-90D6-20C6-A8D8
TEST(ChargeVoltage, TheFullCellReserveWorksEvenWithTheFactoryLimit)
{
    VoltageRig rig;
    ASSERT_TRUE(rig.start());
    rig.keeper.noteCharge(power::StateOfCharge{power_test::kStopCharge});
    rig.bus.setByte(power::kRegChargeVoltage, power_test::kResetVoltageByte);
    ASSERT_TRUE(rig.round());
    EXPECT_FALSE(rig.charging());
    EXPECT_EQ(rig.keeper.decision().reason, ChargeHoldReason::Full);
}

// uses-cert: stamp GOLD 77CA-2E3F-4C7E-2538
TEST(ChargeVoltage, AnotherPartIsNotReadAsALimit)
{
    VoltageRig rig;
    rig.bus.setByte(power::ChargerRegister{power_test::kExpectedPartRegister},
                    power_test::kLowPartByte);
    const auto read = rig.charger.chargeVoltageLimit();
    ASSERT_FALSE(read.has_value());
    EXPECT_EQ(read.error(), PlatformError::WrongDevice);
}
