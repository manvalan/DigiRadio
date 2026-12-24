// uses-cert: stamp-file GOLD 53BA-5209-E901-3040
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
// uses-cert: stamp GOLD A53F-ECC4-5C7D-1EC9
struct VoltageRig {
    // uses-cert: stamp GOLD 5226-836F-0724-34BC
    VoltageRig()
    {
        fitment.value = power::BatteryFitted::Yes;
    }

    /// Runs the start-up and returns how it ended.
    // uses-cert: stamp GOLD 98B3-0A2B-4914-BC3B
    bool start()
    {
        return charger.configureSafeCharge(limit).has_value();
    }

    /// One round without faults.
    // uses-cert: stamp GOLD D084-72B4-E48F-6208
    bool round()
    {
        return keeper.tick(power::FaultReading{}, kStart).has_value();
    }

    // uses-cert: stamp GOLD DE4F-99A7-8CA1-D8F2
    [[nodiscard]] std::uint8_t voltageByte()
    {
        return bus.byteAt(power::kRegChargeVoltage);
    }

    // uses-cert: stamp GOLD 421D-617A-0052-D850
    [[nodiscard]] bool charging()
    {
        return (bus.byteAt(power::kRegPowerOnConfig) &
                power_test::kExpectedChargeEnableBit) != 0;
    }

    /// Puts REG06 and CHG_CONFIG back as a reset of the chip does.
    // uses-cert: stamp GOLD 96EC-E4A5-7C4D-D15C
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
// uses-cert: stamp GOLD F933-BF10-E15B-A189
bool turnsChargeOn(const power_test::RegisterWrite& write)
{
    return write.reg == power::kRegPowerOnConfig &&
        (write.value & power_test::kExpectedChargeEnableBit) != 0;
}

/// True when the write sets REG03 with the charge off.
// uses-cert: stamp GOLD 4145-B285-19F0-B98D
bool turnsChargeOff(const power_test::RegisterWrite& write)
{
    return write.reg == power::kRegPowerOnConfig && !turnsChargeOn(write);
}

/// True when the writes from the given one on keep the order: REG03 with
/// the charge off, then REG06, and only then the charge on.
// uses-cert: stamp GOLD 9153-ACE2-FFC9-1CC9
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

// uses-cert: stamp GOLD 6915-F88C-9953-A24F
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

// uses-cert: stamp GOLD 66FC-A07E-F87A-1171
TEST(ChargeVoltage, TheChargeGoesOnOnlyAfterTheLimit)
{
    VoltageRig rig;
    ASSERT_TRUE(rig.start());
    ASSERT_TRUE(rig.round());
    EXPECT_TRUE(rig.charging());
    EXPECT_TRUE(offThenVoltageThenOn(rig.bus.writes(), 0));
}

// uses-cert: stamp GOLD 2453-96AC-EAAB-6B2A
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

// uses-cert: stamp GOLD F530-AB86-7F56-B9A8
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

// uses-cert: stamp GOLD 0434-0E9D-9299-421F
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

// uses-cert: stamp GOLD 0C45-0817-6B56-2A65
TEST(ChargeVoltage, IsWrittenWithoutABatteryAndTheChargeStaysOff)
{
    VoltageRig rig;
    rig.fitment.value = power::BatteryFitted::No;
    ASSERT_TRUE(rig.start());
    ASSERT_TRUE(rig.round());
    EXPECT_EQ(rig.voltageByte(), power_test::kSafeVoltageByte);
    EXPECT_FALSE(rig.charging());
}

// uses-cert: stamp GOLD 89FE-B768-A333-D4D7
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

// uses-cert: stamp GOLD 46D0-6180-07BC-EA33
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

// uses-cert: stamp GOLD 0C1C-7626-86A9-624A
TEST(ChargeVoltage, AnotherPartIsNotReadAsALimit)
{
    VoltageRig rig;
    rig.bus.setByte(power::ChargerRegister{power_test::kExpectedPartRegister},
                    power_test::kLowPartByte);
    const auto read = rig.charger.chargeVoltageLimit();
    ASSERT_FALSE(read.has_value());
    EXPECT_EQ(read.error(), PlatformError::WrongDevice);
}
