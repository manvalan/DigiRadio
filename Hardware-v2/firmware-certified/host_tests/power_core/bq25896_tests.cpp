// uses-cert: stamp-file GOLD 7286-22EB-62F3-A51A
/// @file
/// Host tests of the safe charge configuration of the BQ25896.

#include <algorithm>

#include <gtest/gtest.h>

#include "fake_i2c_bus.hpp"
#include "power/bq25896.hpp"
#include "power/bq25896_registers.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using platform::PlatformError;
using power_test::BusFaults;
using power_test::RecordingI2cBus;

/// Runs the safe configuration with the highest current the board allows.
// uses-cert: stamp GOLD 72B5-28D5-675F-7925
platform::PlatformResult<power::StartupReport> configure(
    platform::II2cBus& bus)
{
    const auto limit =
        power::ChargeLimit::make(power::kMaxCharge);
    power::Bq25896 charger{bus};
    return charger.configureSafeCharge(*limit);
}

/// True when every write to REG04 asked at most for 1024 mA.
// uses-cert: stamp GOLD DAB4-2DF1-3B90-CD4E
bool chargeWritesAreSafe(const RecordingI2cBus& bus)
{
    return std::ranges::all_of(bus.writes(), [](const auto& write) {
        return write.reg != power::kRegChargeCurrent ||
               (write.value & power::kIchgMask.value()) <=
                   power_test::kExpectedMaxChargeCode;
    });
}

/// True when the last write asked REG03 to stop the charge.
// uses-cert: stamp GOLD 0BEE-9510-5576-AD8A
bool endsAskingChargeOff(const RecordingI2cBus& bus)
{
    const auto& last = bus.writes().back();
    return last.reg == power::kRegPowerOnConfig &&
           (last.value & power_test::kExpectedChargeEnableBit) == 0;
}

/// Expects the first error, then CHG_CONFIG written 0 and read back.
// uses-cert: stamp GOLD D8D2-3EF8-7011-052E
void expectConfigureEndsNotCharging(
    RecordingI2cBus& bus, PlatformError error)
{
    const auto report = configure(bus);
    ASSERT_FALSE(report.has_value());
    EXPECT_EQ(report.error(), error);
    ASSERT_FALSE(bus.writes().empty());
    EXPECT_TRUE(endsAskingChargeOff(bus));
    EXPECT_EQ(bus.reads().back(), power::kRegPowerOnConfig);
    EXPECT_EQ(bus.byteAt(power::kRegPowerOnConfig)
                  & power_test::kExpectedChargeEnableBit,
              0);
}

/// The same for a charger with the given faults.
// uses-cert: stamp GOLD 50C3-B39B-ACEA-734F
void expectEndsNotCharging(const BusFaults& faults, PlatformError error)
{
    RecordingI2cBus bus;
    bus.inject(faults);
    expectConfigureEndsNotCharging(bus, error);
}

/// Expects the error, no more writes than the given number before the one
/// that turns the charge off.
// uses-cert: stamp GOLD 912B-F32C-6C23-A42D
void expectFailure(
    const BusFaults& faults, PlatformError error, std::size_t writes)
{
    RecordingI2cBus bus;
    bus.inject(faults);
    const auto report = configure(bus);
    ASSERT_FALSE(report.has_value());
    EXPECT_EQ(report.error(), error);
    EXPECT_EQ(bus.writes().size(), writes + 1);
    EXPECT_TRUE(endsAskingChargeOff(bus));
}

/// REG14, spelled by the tests on their own.
constexpr power::ChargerRegister kPartRegister{
    power_test::kExpectedPartRegister};

/// Times REG14 was read.
// uses-cert: stamp GOLD 4C72-5137-C252-63C0
std::ptrdiff_t identityReads(const RecordingI2cBus& bus)
{
    return std::ranges::count(bus.reads(), kPartRegister);
}

/// Tries every operation that can write, on a chip with this REG14 byte.
// uses-cert: stamp GOLD 71DB-5568-A0FC-00E7
void expectNeverWritten(std::uint8_t part)
{
    RecordingI2cBus bus;
    bus.setByte(kPartRegister, part);
    power::Bq25896 charger{bus};
    const auto limit = power::ChargeLimit::make(power::kMaxCharge);
    const auto report = charger.configureSafeCharge(*limit);
    ASSERT_FALSE(report.has_value());
    EXPECT_EQ(report.error(), PlatformError::WrongDevice);
    EXPECT_FALSE(charger.setCharge(power::ChargeEnable::Disabled));
    EXPECT_FALSE(charger.setCharge(power::ChargeEnable::Enabled));
    EXPECT_TRUE(bus.writes().empty());
    EXPECT_EQ(identityReads(bus), 1);
}

}  // namespace

// uses-cert: stamp GOLD A991-F1DA-5CB3-3496
TEST(Bq25896, WritesTheSafeValuesAndKeepsTheOtherBits)
{
    RecordingI2cBus bus;
    ASSERT_TRUE(configure(bus).has_value());
    EXPECT_EQ(bus.byteAt(power::kRegChargeCurrent),
              power_test::kSafeChargeByte);
    EXPECT_EQ(bus.byteAt(power::kRegTimerControl),
              power_test::kSafeTimerByte);
    EXPECT_EQ(bus.byteAt(power::kRegPowerOnConfig),
              power_test::kSafeConfigByte);
}

// uses-cert: stamp GOLD 6C76-5F6A-BA9D-92D0
TEST(Bq25896, WritesTheChargeProfile)
{
    RecordingI2cBus bus;
    ASSERT_TRUE(configure(bus).has_value());
    EXPECT_EQ(bus.byteAt(power::kRegChargeTermination),
              power_test::kSafeTerminationByte);
    EXPECT_EQ(bus.byteAt(power::kRegThermalControl),
              power_test::kSafeThermalByte);
}

// uses-cert: stamp GOLD D898-6C18-5B98-7DEA
TEST(Bq25896, ProfileThatDoesNotStickLeavesTheChargeOff)
{
    expectEndsNotCharging({.stuckWrite = power::kRegThermalControl},
                          PlatformError::Driver);
    expectEndsNotCharging({.refusedWrite = power::kRegChargeTermination},
                          PlatformError::Nack);
}

// uses-cert: stamp GOLD EDFC-D58D-5A6A-C860
TEST(Bq25896Audit, IntactAfterTheStartUpAndWritesNothing)
{
    RecordingI2cBus bus;
    power::Bq25896 charger{bus};
    const auto limit = power::ChargeLimit::make(power::kMaxCharge);
    ASSERT_TRUE(charger.configureSafeCharge(*limit).has_value());
    const std::size_t before = bus.writes().size();
    const auto audit = charger.auditSafeSettings(*limit);
    ASSERT_TRUE(audit.has_value());
    EXPECT_EQ(*audit, power::SettingsAudit::Intact);
    EXPECT_EQ(bus.writes().size(), before);
}

// uses-cert: stamp GOLD 64C6-20DF-1EB3-9C98
TEST(Bq25896Audit, ChargerBackAtItsDefaultsIsChanged)
{
    RecordingI2cBus bus;
    power::Bq25896 charger{bus};
    const auto limit = power::ChargeLimit::make(power::kMaxCharge);
    ASSERT_TRUE(charger.configureSafeCharge(*limit).has_value());
    bus.setByte(power::kRegChargeCurrent, power_test::kResetChargeByte);
    const auto audit = charger.auditSafeSettings(*limit);
    ASSERT_TRUE(audit.has_value());
    EXPECT_EQ(*audit, power::SettingsAudit::Changed);
}

// uses-cert: stamp GOLD 3C1A-95F0-12E6-BE21
TEST(Bq25896Audit, LostProfileIsChanged)
{
    RecordingI2cBus bus;
    power::Bq25896 charger{bus};
    const auto limit = power::ChargeLimit::make(power::kMaxCharge);
    ASSERT_TRUE(charger.configureSafeCharge(*limit).has_value());
    bus.setByte(power::kRegThermalControl, power_test::kResetThermalByte);
    const auto audit = charger.auditSafeSettings(*limit);
    ASSERT_TRUE(audit.has_value());
    EXPECT_EQ(*audit, power::SettingsAudit::Changed);
}

// uses-cert: stamp GOLD EE64-A60B-3B43-B203
TEST(Bq25896Audit, UnreadableRegisterIsItsError)
{
    RecordingI2cBus bus;
    power::Bq25896 charger{bus};
    const auto limit = power::ChargeLimit::make(power::kMaxCharge);
    ASSERT_TRUE(charger.configureSafeCharge(*limit).has_value());
    bus.inject({.refusedRead = power::kRegTimerControl,
                .readError = PlatformError::Timeout});
    const auto audit = charger.auditSafeSettings(*limit);
    ASSERT_FALSE(audit.has_value());
    EXPECT_EQ(audit.error(), PlatformError::Timeout);
}

// uses-cert: stamp GOLD 2E8F-01CF-90E9-B5FF
TEST(Bq25896Audit, OtherPartIsWrongDevice)
{
    RecordingI2cBus bus;
    bus.setByte(kPartRegister, power_test::kLowPartByte);
    power::Bq25896 charger{bus};
    const auto limit = power::ChargeLimit::make(power::kMaxCharge);
    const auto audit = charger.auditSafeSettings(*limit);
    ASSERT_FALSE(audit.has_value());
    EXPECT_EQ(audit.error(), PlatformError::WrongDevice);
    EXPECT_TRUE(bus.writes().empty());
}

// uses-cert: stamp GOLD D555-CC8E-8549-881A
TEST(Bq25896, KeepsTheBitAboveTheChargeCurrent)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegChargeCurrent, power_test::kPumpxChargeByte);
    ASSERT_TRUE(configure(bus).has_value());
    EXPECT_EQ(bus.byteAt(power::kRegChargeCurrent),
              power_test::kSafePumpxChargeByte);
}

// uses-cert: stamp GOLD 5839-6A6A-1AEA-C733
TEST(Bq25896, LimitsTheCurrentBeforeAnythingElse)
{
    RecordingI2cBus bus;
    ASSERT_TRUE(configure(bus).has_value());
    ASSERT_EQ(bus.writes().size(), power_test::kSafeWriteCount);
    EXPECT_EQ(bus.writes().front().reg, power::kRegChargeCurrent);
    EXPECT_EQ(bus.writes().back().reg, power::kRegThermalControl);
    EXPECT_TRUE(chargeWritesAreSafe(bus));
}

// uses-cert: stamp GOLD 0785-4C40-A681-36F9
TEST(Bq25896, AbsentChargerIsNackedAndNothingIsOk)
{
    platform_test::FakeI2cBus bus;
    const auto report = configure(bus);
    ASSERT_FALSE(report.has_value());
    EXPECT_EQ(report.error(), PlatformError::Nack);
    EXPECT_EQ(bus.calls().size(), 2U);
}

// uses-cert: stamp GOLD 8C22-8705-E293-6BDD
TEST(Bq25896, RefusedCurrentWriteStopsEverything)
{
    expectFailure({.refusedWrite = power::kRegChargeCurrent},
                  PlatformError::Nack, 1);
}

// uses-cert: stamp GOLD 561F-2447-1364-0D01
TEST(Bq25896, CurrentThatDoesNotStickStopsEverything)
{
    expectFailure({.stuckWrite = power::kRegChargeCurrent},
                  PlatformError::Driver, 1);
}

// uses-cert: stamp GOLD 95A3-594F-C852-A06C
TEST(Bq25896, WatchdogThatDoesNotStickStopsBeforeSysMin)
{
    expectFailure({.stuckWrite = power::kRegTimerControl},
                  PlatformError::Driver, power_test::kWritesUpToWatchdog);
}

// uses-cert: stamp GOLD 772A-8745-05A3-98C8
TEST(Bq25896, CurrentResetBeforeTheWatchdogIsOffIsNotOk)
{
    expectFailure({.expiryAfterWrite = power::kRegTimerControl},
                  PlatformError::Driver, power_test::kWritesUpToWatchdog);
}

// uses-cert: stamp GOLD B0E1-E62E-67E2-2A6D
TEST(Bq25896, ChargeEnabledAgainBeforeTheWatchdogIsOffIsNotOk)
{
    expectFailure({.chargeBackAfterWrite = power::kRegTimerControl},
                  PlatformError::Driver, power_test::kWritesUpToWatchdog);
}

// uses-cert: stamp GOLD 48F0-1327-3C51-7A32
TEST(Bq25896, SysMinThatDoesNotStickIsNotOk)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegPowerOnConfig,
                power_test::kResetChargeOffConfigByte);
    bus.inject({.stuckWrite = power::kRegPowerOnConfig});
    const auto report = configure(bus);
    ASSERT_FALSE(report.has_value());
    EXPECT_EQ(report.error(), PlatformError::Driver);
    EXPECT_EQ(bus.writes().size(), power_test::kSysMinWrite + 1);
    EXPECT_TRUE(endsAskingChargeOff(bus));
}

// uses-cert: stamp GOLD 9C60-D23C-F10F-7DA6
TEST(Bq25896, DisablesTheChargeRightAfterTheCurrentAndReadsItBack)
{
    RecordingI2cBus bus;
    ASSERT_TRUE(configure(bus).has_value());
    ASSERT_GE(bus.writes().size(), power_test::kWritesUpToChargeOff);
    const auto& second = bus.writes()[1];
    EXPECT_EQ(second.reg, power::kRegPowerOnConfig);
    EXPECT_EQ(second.value & power_test::kExpectedChargeEnableBit, 0);
    EXPECT_EQ(bus.byteAt(power::kRegPowerOnConfig)
                  & power_test::kExpectedChargeEnableBit,
              0);
}

// uses-cert: stamp GOLD 4406-A79B-E91D-5D38
TEST(Bq25896, ChargeThatStaysEnabledIsNotOk)
{
    expectFailure({.stuckWrite = power::kRegPowerOnConfig},
                  PlatformError::Driver, power_test::kWritesUpToChargeOff);
}

// uses-cert: stamp GOLD 28E1-D015-389E-4BD6
TEST(Bq25896, UnreadableFaultRegisterIsNotOk)
{
    expectFailure({.refusedRead = power::kRegFault}, PlatformError::Nack,
                  power_test::kSafeWriteCount);
}

// uses-cert: stamp GOLD D2E4-1942-236B-798A
TEST(Bq25896, ReportsAWatchdogFaultWithoutFailing)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegFault, power_test::kWatchdogFaultByte);
    const auto report = configure(bus);
    ASSERT_TRUE(report.has_value());
    EXPECT_EQ(report->watchdog, power::WatchdogHistory::Expired);
    EXPECT_EQ(report->latched.raw().value(), power_test::kWatchdogFaultByte);
}

// uses-cert: stamp GOLD 740F-D942-7857-ADDC
TEST(Bq25896, ReportsOtherFaultsWithoutAWatchdogFault)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegFault, power_test::kBatteryFaultByte);
    const auto report = configure(bus);
    ASSERT_TRUE(report.has_value());
    EXPECT_EQ(report->watchdog, power::WatchdogHistory::NotExpired);
    EXPECT_EQ(report->latched.raw().value(), power_test::kBatteryFaultByte);
}

// uses-cert: stamp GOLD EAA5-0DDD-3553-F5C6
TEST(Bq25896, RefusedCurrentWriteLeavesTheChargeOff)
{
    expectEndsNotCharging({.refusedWrite = power::kRegChargeCurrent},
                          PlatformError::Nack);
}

// uses-cert: stamp GOLD B7A9-F2B6-699D-D3A8
TEST(Bq25896, UnstuckCurrentLeavesTheChargeOff)
{
    expectEndsNotCharging({.stuckWrite = power::kRegChargeCurrent},
                          PlatformError::Driver);
}

// uses-cert: stamp GOLD D709-881A-1600-6A3C
TEST(Bq25896, UnreadableCurrentLeavesTheChargeOff)
{
    expectEndsNotCharging({.refusedRead = power::kRegChargeCurrent},
                          PlatformError::Nack);
}

// uses-cert: stamp GOLD EBEB-ADF3-0D74-28A6
TEST(Bq25896, RefusedChargeDisableIsTriedAgain)
{
    RecordingI2cBus bus;
    bus.refusedWriteNumber = power_test::kWritesUpToChargeOff;
    expectConfigureEndsNotCharging(bus, PlatformError::Nack);
}

// uses-cert: stamp GOLD 6F1B-272B-27AE-BA32
TEST(Bq25896, RefusedWatchdogWriteLeavesTheChargeOff)
{
    expectEndsNotCharging({.refusedWrite = power::kRegTimerControl},
                          PlatformError::Nack);
}

// uses-cert: stamp GOLD 1E72-2BDD-A17B-1A2E
TEST(Bq25896, UnstuckWatchdogLeavesTheChargeOff)
{
    expectEndsNotCharging({.stuckWrite = power::kRegTimerControl},
                          PlatformError::Driver);
}

// uses-cert: stamp GOLD CABB-D988-EC24-16E5
TEST(Bq25896, UnreadableWatchdogLeavesTheChargeOff)
{
    expectEndsNotCharging({.refusedRead = power::kRegTimerControl},
                          PlatformError::Nack);
}

// uses-cert: stamp GOLD F9AE-844E-FE47-9570
TEST(Bq25896, CurrentResetLeavesTheChargeOff)
{
    expectEndsNotCharging({.expiryAfterWrite = power::kRegTimerControl},
                          PlatformError::Driver);
}

// uses-cert: stamp GOLD 295E-DAAA-3FE1-18D8
TEST(Bq25896, ChargeEnabledAgainIsTurnedOff)
{
    expectEndsNotCharging({.chargeBackAfterWrite = power::kRegTimerControl},
                          PlatformError::Driver);
}

// uses-cert: stamp GOLD C047-6FBF-1C8D-91D4
TEST(Bq25896, RefusedSysMinWriteLeavesTheChargeOff)
{
    RecordingI2cBus bus;
    bus.refusedWriteNumber = power_test::kSysMinWrite;
    expectConfigureEndsNotCharging(bus, PlatformError::Nack);
}

// uses-cert: stamp GOLD 0154-8034-3A90-A423
TEST(Bq25896, UnreadableFaultRegisterLeavesTheChargeOff)
{
    expectEndsNotCharging({.refusedRead = power::kRegFault},
                          PlatformError::Nack);
}

// uses-cert: stamp GOLD 7633-FDFA-70C6-E819
TEST(Bq25896, FailedChargeOffDoesNotHideTheFirstError)
{
    expectFailure({.refusedWrite = power::kRegPowerOnConfig,
                   .stuckWrite = power::kRegChargeCurrent},
                  PlatformError::Driver, 1);
}

// uses-cert: stamp GOLD E5A4-C28C-48F2-A5F6
TEST(Bq25896Identity, ForeignPartNumberIsNeverWritten)
{
    expectNeverWritten(power_test::kLowPartByte);
    expectNeverWritten(power_test::kMiddlePartByte);
    expectNeverWritten(power_test::kHighPartByte);
}

// uses-cert: stamp GOLD 9809-835C-099F-5AF2
TEST(Bq25896Identity, BitsOutsideThePartNumberDoNotMatter)
{
    RecordingI2cBus bus;
    bus.setByte(kPartRegister, power_test::kOtherBitsPartByte);
    ASSERT_TRUE(configure(bus).has_value());
    EXPECT_EQ(bus.writes().size(), power_test::kSafeWriteCount);
}

// uses-cert: stamp GOLD 6D1A-E6C4-D97F-D952
TEST(Bq25896Identity, UnreadableIdentityIsNeverWrittenAndReadAgain)
{
    RecordingI2cBus bus;
    bus.inject({.refusedRead = kPartRegister,
                .readError = PlatformError::Timeout});
    power::Bq25896 charger{bus};
    const auto limit = power::ChargeLimit::make(power::kMaxCharge);
    const auto refused = charger.configureSafeCharge(*limit);
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.error(), PlatformError::Timeout);
    EXPECT_TRUE(bus.writes().empty());
    bus.inject({});
    EXPECT_TRUE(charger.configureSafeCharge(*limit).has_value());
    EXPECT_EQ(bus.writes().size(), power_test::kSafeWriteCount);
}

// uses-cert: stamp GOLD 3FA6-39F0-36AA-BB8B
TEST(Bq25896Identity, ReadOnceAndREG14NeverWritten)
{
    RecordingI2cBus bus;
    power::Bq25896 charger{bus};
    const auto limit = power::ChargeLimit::make(power::kMaxCharge);
    ASSERT_TRUE(charger.configureSafeCharge(*limit).has_value());
    ASSERT_TRUE(charger.setCharge(power::ChargeEnable::Enabled));
    ASSERT_TRUE(charger.status().has_value());
    EXPECT_EQ(identityReads(bus), 1);
    EXPECT_TRUE(std::ranges::none_of(bus.writes(), [](const auto& write) {
        return write.reg == kPartRegister;
    }));
}

// uses-cert: stamp GOLD 54B9-6F9C-51AB-6896
TEST(Bq25896Identity, StatusOfAForeignChipIsWrongDevice)
{
    RecordingI2cBus bus;
    bus.setByte(kPartRegister, power_test::kLowPartByte);
    power::Bq25896 charger{bus};
    const auto status = charger.status();
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::WrongDevice);
}
