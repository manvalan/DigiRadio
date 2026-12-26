// uses-cert: stamp-file GOLD 4BF4-B833-7F01-D179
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
// uses-cert: stamp GOLD 125F-EB0B-2AE3-9C10
platform::PlatformResult<power::StartupReport> configure(
    platform::II2cBus& bus)
{
    const auto limit =
        power::ChargeLimit::make(power::kMaxCharge);
    power::Bq25896 charger{bus};
    return charger.configureSafeCharge(*limit);
}

/// True when every write to REG04 asked at most for 1024 mA.
// uses-cert: stamp GOLD F7F0-F811-7D5D-2F2B
bool chargeWritesAreSafe(const RecordingI2cBus& bus)
{
    return std::ranges::all_of(bus.writes(), [](const auto& write) {
        return write.reg != power::kRegChargeCurrent ||
               (write.value & power::kIchgMask.value()) <=
                   power_test::kExpectedMaxChargeCode;
    });
}

/// True when the last write asked REG03 to stop the charge.
// uses-cert: stamp GOLD E1F8-0CAF-46FE-E6A6
bool endsAskingChargeOff(const RecordingI2cBus& bus)
{
    const auto& last = bus.writes().back();
    return last.reg == power::kRegPowerOnConfig &&
           (last.value & power_test::kExpectedChargeEnableBit) == 0;
}

/// Expects the first error, then CHG_CONFIG written 0 and read back.
// uses-cert: stamp GOLD 6CCD-33CE-0452-88C2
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
// uses-cert: stamp GOLD D86F-4472-F145-EF47
void expectEndsNotCharging(const BusFaults& faults, PlatformError error)
{
    RecordingI2cBus bus;
    bus.inject(faults);
    expectConfigureEndsNotCharging(bus, error);
}

/// Expects the error, no more writes than the given number before the one
/// that turns the charge off.
// uses-cert: stamp GOLD B1DD-FDA4-C8C6-9FD3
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
// uses-cert: stamp GOLD CA42-1F00-A911-B549
std::ptrdiff_t identityReads(const RecordingI2cBus& bus)
{
    return std::ranges::count(bus.reads(), kPartRegister);
}

/// Tries every operation that can write, on a chip with this REG14 byte.
// uses-cert: stamp GOLD F0BF-1C23-E3AB-57B5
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

// uses-cert: stamp GOLD 7715-4B06-A4B7-6F17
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

// uses-cert: stamp GOLD 8E6A-E6DD-6631-DA04
TEST(Bq25896, WritesTheChargeProfile)
{
    RecordingI2cBus bus;
    ASSERT_TRUE(configure(bus).has_value());
    EXPECT_EQ(bus.byteAt(power::kRegChargeTermination),
              power_test::kSafeTerminationByte);
    EXPECT_EQ(bus.byteAt(power::kRegThermalControl),
              power_test::kSafeThermalByte);
}

// uses-cert: stamp GOLD F827-A647-F045-8A3A
TEST(Bq25896, ProfileThatDoesNotStickLeavesTheChargeOff)
{
    expectEndsNotCharging({.stuckWrite = power::kRegThermalControl},
                          PlatformError::Driver);
    expectEndsNotCharging({.refusedWrite = power::kRegChargeTermination},
                          PlatformError::Nack);
}

// uses-cert: stamp GOLD 9B45-9A83-A320-CB75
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

// uses-cert: stamp GOLD D3A8-0447-956F-B396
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

// uses-cert: stamp GOLD 8121-1021-8C82-79B9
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

// uses-cert: stamp GOLD 8C56-2AC6-632C-8293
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

// uses-cert: stamp GOLD B217-23D8-3B50-E2C8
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

// uses-cert: stamp GOLD 4D56-FF79-2B6D-5E0B
TEST(Bq25896, KeepsTheBitAboveTheChargeCurrent)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegChargeCurrent, power_test::kPumpxChargeByte);
    ASSERT_TRUE(configure(bus).has_value());
    EXPECT_EQ(bus.byteAt(power::kRegChargeCurrent),
              power_test::kSafePumpxChargeByte);
}

// uses-cert: stamp GOLD 9B74-D420-B538-5DB8
TEST(Bq25896, LimitsTheCurrentBeforeAnythingElse)
{
    RecordingI2cBus bus;
    ASSERT_TRUE(configure(bus).has_value());
    ASSERT_EQ(bus.writes().size(), power_test::kSafeWriteCount);
    EXPECT_EQ(bus.writes().front().reg, power::kRegChargeCurrent);
    EXPECT_EQ(bus.writes().back().reg, power::kRegThermalControl);
    EXPECT_TRUE(chargeWritesAreSafe(bus));
}

/// The order the Architect fixed on 26/12 (registri-carica-bq.md, 3.4):
/// the charge limit, then the charge off, back to back in the same call.
// uses-cert: stamp GOLD 13B9-4B4B-5123-26C5
TEST(Bq25896, WritesTheChargeLimitThenTheChargeOffBackToBack)
{
    RecordingI2cBus bus;
    ASSERT_TRUE(configure(bus).has_value());
    ASSERT_GE(bus.writes().size(), 2U);
    EXPECT_EQ(bus.writes()[0].reg, power::kRegChargeCurrent);
    EXPECT_EQ(bus.writes()[1].reg, power::kRegPowerOnConfig);
    EXPECT_EQ(bus.writes()[1].value & power_test::kExpectedChargeEnableBit,
              0);
    EXPECT_TRUE(chargeWritesAreSafe(bus));
}

// uses-cert: stamp GOLD 34C7-A1E8-9726-20EB
TEST(Bq25896, AbsentChargerIsNackedAndNothingIsOk)
{
    platform_test::FakeI2cBus bus;
    const auto report = configure(bus);
    ASSERT_FALSE(report.has_value());
    EXPECT_EQ(report.error(), PlatformError::Nack);
    EXPECT_EQ(bus.calls().size(), 2U);
}

// uses-cert: stamp GOLD 54B9-69C1-1D7D-8F25
TEST(Bq25896, RefusedCurrentWriteStopsEverything)
{
    expectFailure({.refusedWrite = power::kRegChargeCurrent},
                  PlatformError::Nack, 1);
}

// uses-cert: stamp GOLD 5C7E-95DC-7D05-F07A
TEST(Bq25896, CurrentThatDoesNotStickStopsEverything)
{
    expectFailure({.stuckWrite = power::kRegChargeCurrent},
                  PlatformError::Driver, 1);
}

// uses-cert: stamp GOLD 1F37-1867-B1AE-A359
TEST(Bq25896, WatchdogThatDoesNotStickStopsBeforeSysMin)
{
    expectFailure({.stuckWrite = power::kRegTimerControl},
                  PlatformError::Driver, power_test::kWritesUpToWatchdog);
}

// uses-cert: stamp GOLD 6C1B-221A-739A-5212
TEST(Bq25896, CurrentResetBeforeTheWatchdogIsOffIsNotOk)
{
    expectFailure({.expiryAfterWrite = power::kRegTimerControl},
                  PlatformError::Driver, power_test::kWritesUpToWatchdog);
}

// uses-cert: stamp GOLD 2FBF-D952-3F14-6A9D
TEST(Bq25896, ChargeEnabledAgainBeforeTheWatchdogIsOffIsNotOk)
{
    expectFailure({.chargeBackAfterWrite = power::kRegTimerControl},
                  PlatformError::Driver, power_test::kWritesUpToWatchdog);
}

// uses-cert: stamp GOLD CF7B-35A1-9B05-7002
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

// uses-cert: stamp GOLD CD28-FB03-6042-D54B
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

// uses-cert: stamp GOLD 88A7-2830-AAD7-2AE7
TEST(Bq25896, ChargeThatStaysEnabledIsNotOk)
{
    expectFailure({.stuckWrite = power::kRegPowerOnConfig},
                  PlatformError::Driver, power_test::kWritesUpToChargeOff);
}

// uses-cert: stamp GOLD 2B04-D4E9-878E-8514
TEST(Bq25896, UnreadableFaultRegisterIsNotOk)
{
    expectFailure({.refusedRead = power::kRegFault}, PlatformError::Nack,
                  power_test::kSafeWriteCount);
}

// uses-cert: stamp GOLD 9026-12B7-2159-9331
TEST(Bq25896, ReportsAWatchdogFaultWithoutFailing)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegFault, power_test::kWatchdogFaultByte);
    const auto report = configure(bus);
    ASSERT_TRUE(report.has_value());
    EXPECT_EQ(report->watchdog, power::WatchdogHistory::Expired);
    EXPECT_EQ(report->latched.raw().value(), power_test::kWatchdogFaultByte);
}

// uses-cert: stamp GOLD 7405-BD1C-4B72-32F2
TEST(Bq25896, ReportsOtherFaultsWithoutAWatchdogFault)
{
    RecordingI2cBus bus;
    bus.setByte(power::kRegFault, power_test::kBatteryFaultByte);
    const auto report = configure(bus);
    ASSERT_TRUE(report.has_value());
    EXPECT_EQ(report->watchdog, power::WatchdogHistory::NotExpired);
    EXPECT_EQ(report->latched.raw().value(), power_test::kBatteryFaultByte);
}

// uses-cert: stamp GOLD 3BF7-F16D-FEF9-566F
TEST(Bq25896, RefusedCurrentWriteLeavesTheChargeOff)
{
    expectEndsNotCharging({.refusedWrite = power::kRegChargeCurrent},
                          PlatformError::Nack);
}

// uses-cert: stamp GOLD 0F53-DD95-9416-A3B9
TEST(Bq25896, UnstuckCurrentLeavesTheChargeOff)
{
    expectEndsNotCharging({.stuckWrite = power::kRegChargeCurrent},
                          PlatformError::Driver);
}

// uses-cert: stamp GOLD 04F8-42BF-E878-DDCC
TEST(Bq25896, UnreadableCurrentLeavesTheChargeOff)
{
    expectEndsNotCharging({.refusedRead = power::kRegChargeCurrent},
                          PlatformError::Nack);
}

// uses-cert: stamp GOLD 6503-3990-E794-1307
TEST(Bq25896, RefusedChargeDisableIsTriedAgain)
{
    RecordingI2cBus bus;
    bus.refusedWriteNumber = power_test::kWritesUpToChargeOff;
    expectConfigureEndsNotCharging(bus, PlatformError::Nack);
}

// uses-cert: stamp GOLD C9BE-2341-61D3-D73B
TEST(Bq25896, RefusedWatchdogWriteLeavesTheChargeOff)
{
    expectEndsNotCharging({.refusedWrite = power::kRegTimerControl},
                          PlatformError::Nack);
}

// uses-cert: stamp GOLD 571B-CC90-3B52-FB84
TEST(Bq25896, UnstuckWatchdogLeavesTheChargeOff)
{
    expectEndsNotCharging({.stuckWrite = power::kRegTimerControl},
                          PlatformError::Driver);
}

// uses-cert: stamp GOLD 7654-BE95-614B-A732
TEST(Bq25896, UnreadableWatchdogLeavesTheChargeOff)
{
    expectEndsNotCharging({.refusedRead = power::kRegTimerControl},
                          PlatformError::Nack);
}

// uses-cert: stamp GOLD C223-F8F6-7109-B141
TEST(Bq25896, CurrentResetLeavesTheChargeOff)
{
    expectEndsNotCharging({.expiryAfterWrite = power::kRegTimerControl},
                          PlatformError::Driver);
}

// uses-cert: stamp GOLD D911-2779-2257-77E7
TEST(Bq25896, ChargeEnabledAgainIsTurnedOff)
{
    expectEndsNotCharging({.chargeBackAfterWrite = power::kRegTimerControl},
                          PlatformError::Driver);
}

// uses-cert: stamp GOLD 4617-151A-2AED-0429
TEST(Bq25896, RefusedSysMinWriteLeavesTheChargeOff)
{
    RecordingI2cBus bus;
    bus.refusedWriteNumber = power_test::kSysMinWrite;
    expectConfigureEndsNotCharging(bus, PlatformError::Nack);
}

// uses-cert: stamp GOLD 68C0-DCCC-1369-716E
TEST(Bq25896, UnreadableFaultRegisterLeavesTheChargeOff)
{
    expectEndsNotCharging({.refusedRead = power::kRegFault},
                          PlatformError::Nack);
}

// uses-cert: stamp GOLD 3D22-5D5F-096F-7F4C
TEST(Bq25896, FailedChargeOffDoesNotHideTheFirstError)
{
    expectFailure({.refusedWrite = power::kRegPowerOnConfig,
                   .stuckWrite = power::kRegChargeCurrent},
                  PlatformError::Driver, 1);
}

// uses-cert: stamp GOLD 0A43-426B-DC38-44F1
TEST(Bq25896Identity, ForeignPartNumberIsNeverWritten)
{
    expectNeverWritten(power_test::kLowPartByte);
    expectNeverWritten(power_test::kMiddlePartByte);
    expectNeverWritten(power_test::kHighPartByte);
}

// uses-cert: stamp GOLD F9B7-B926-BE45-C429
TEST(Bq25896Identity, BitsOutsideThePartNumberDoNotMatter)
{
    RecordingI2cBus bus;
    bus.setByte(kPartRegister, power_test::kOtherBitsPartByte);
    ASSERT_TRUE(configure(bus).has_value());
    EXPECT_EQ(bus.writes().size(), power_test::kSafeWriteCount);
}

// uses-cert: stamp GOLD 67F4-24C8-826A-C193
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

// uses-cert: stamp GOLD C798-8466-41AE-6D65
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

// uses-cert: stamp GOLD E8CF-3DCE-A50F-D1A0
TEST(Bq25896Identity, StatusOfAForeignChipIsWrongDevice)
{
    RecordingI2cBus bus;
    bus.setByte(kPartRegister, power_test::kLowPartByte);
    power::Bq25896 charger{bus};
    const auto status = charger.status();
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), PlatformError::WrongDevice);
}
