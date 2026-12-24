// uses-cert: stamp-file GOLD 9D5D-6A28-9D11-3147
/// @file
/// Host tests of a charger that REG14 does not identify: nothing is written
/// to it, its check fails with the exact reason, the charge is not kept and
/// no battery can be declared.

#include <algorithm>

#include <gtest/gtest.h>

#include "diag_board/charger_check.hpp"
#include "diag_board_test_constants.hpp"
#include "diag_test_constants.hpp"
#include "expect_reading.hpp"
#include "fake_battery_fitment.hpp"
#include "person_command.hpp"
#include "power/bq25896_registers.hpp"
#include "power/charge_keeper.hpp"
#include "power/identified_battery_fitment.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using platform::PlatformError;
using power::BatteryFitted;

/// Uptime of the start.
constexpr core::Instant<core::ms> kStart{diag_test::kFirstReadAt};

/// REG14, spelled by the tests on their own.
constexpr power::ChargerRegister kPartRegister{
    power_test::kExpectedPartRegister};

/// The power parts over one bus, as a start composes them.
// uses-cert: stamp GOLD 414E-5EF8-EAF8-7EA2
struct Rig {
    power_test::RecordingI2cBus bus;
    power::Bq25896 charger{bus};
    power_test::FakeBatteryFitment stored;
    power::IdentifiedBatteryFitment fitment{stored, charger};
    diag::ChargerCheck check{BatteryFitted::Yes};

    /// Configures the charger and tells the check how it went.
    // uses-cert: stamp GOLD 4336-7244-1E63-A683
    platform::PlatformResult<power::StartupReport> start()
    {
        const auto report = charger.configureSafeCharge(
            *power::ChargeLimit::make(power::kMaxCharge));
        check.onSafeConfig(report, charger.identity(), kStart);
        return report;
    }
};

/// Reads of REG04 so far.
// uses-cert: stamp GOLD B24E-D559-D892-1BDC
std::ptrdiff_t currentReads(const Rig& rig)
{
    return std::ranges::count(rig.bus.reads(), power::kRegChargeCurrent);
}

/// Expects a keeper that only repeats the error of the start-up: its tick
/// never reads REG04, the first step towards charging.
// uses-cert: stamp GOLD D5D9-1AFB-4436-9946
void expectKeeperStopped(
    Rig& rig, const platform::PlatformResult<power::StartupReport>& report)
{
    power::ChargeKeeper keeper{{rig.charger, rig.fitment,
                                power::ChargeSafety::fromBoot(report),
                                *power::ChargeLimit::make(power::kMaxCharge)}};
    rig.stored.value = BatteryFitted::Yes;
    const std::ptrdiff_t before = currentReads(rig);
    const auto kept = keeper.tick(power::FaultReading{}, kStart);
    ASSERT_FALSE(kept.has_value());
    EXPECT_EQ(kept.error(), report.error());
    EXPECT_EQ(keeper.decision().reason,
              power::ChargeHoldReason::NotIdentified);
    EXPECT_NE(keeper.decision().state, power::ChargeState::On);
    EXPECT_EQ(currentReads(rig), before);
}

/// Expects that whatever was written only turned the charge off.
// uses-cert: stamp GOLD 5F86-8F63-CB67-4872
void expectOnlyChargeOffWrites(const Rig& rig)
{
    for (const auto& write : rig.bus.writes()) {
        EXPECT_EQ(write.reg, power::kRegPowerOnConfig);
        EXPECT_EQ(write.value & power_test::kExpectedChargeEnableBit, 0);
    }
}

/// Expects a refused "battery fitted: yes" and an accepted "no".
// uses-cert: stamp GOLD A85D-3658-4AD1-4951
void expectNoBatteryDeclarable(Rig& rig)
{
    rig.stored.value = BatteryFitted::No;
    const auto refused =
        rig.fitment.set(power_test::command(), BatteryFitted::Yes);
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.error(), PlatformError::ChargerNotIdentified);
    EXPECT_EQ(rig.stored.writes, 0);
    EXPECT_EQ(rig.fitment.fitted(), BatteryFitted::No);
    EXPECT_TRUE(
        rig.fitment.set(power_test::command(), BatteryFitted::No).has_value());
}

/// Runs start, keeper, poll and preference; expects the detail and not one
/// write on the bus.
// uses-cert: stamp GOLD DD97-C609-E730-647E
void expectUntouched(Rig& rig, const char* detail)
{
    const auto report = rig.start();
    ASSERT_FALSE(report.has_value());
    expectKeeperStopped(rig, report);
    rig.check.onStatus(rig.charger.status(), diag_test::kLaterReadMs);
    diag_test::expectReading(rig.check, diag::Outcome::Failed, detail);
    expectNoBatteryDeclarable(rig);
    EXPECT_TRUE(rig.bus.writes().empty());
}

}  // namespace

// uses-cert: stamp GOLD 6CF1-35A0-B40D-02DE
TEST(UnidentifiedCharger, UnreadablePartNumberIsNeverWritten)
{
    Rig rig;
    rig.bus.inject({.refusedRead = kPartRegister,
                    .readError = PlatformError::Timeout});
    EXPECT_EQ(rig.charger.identity(), power::ChargerIdentity::Unread);
    expectUntouched(rig, "not_identified_read_charge_on");
}

// uses-cert: stamp GOLD 153D-1220-7CD0-D13B
TEST(UnidentifiedCharger, AnotherPartNumberIsNeverWritten)
{
    Rig rig;
    rig.bus.setByte(kPartRegister, power_test::kLowPartByte);
    expectUntouched(rig, "not_identified_part_charge_on");
    EXPECT_EQ(rig.charger.identity(), power::ChargerIdentity::OtherPart);
}

// uses-cert: stamp GOLD D48B-30BF-6D95-6EC9
TEST(UnidentifiedCharger, AnIdentifiedChargerTakesTheDeclaration)
{
    Rig rig;
    ASSERT_TRUE(rig.start().has_value());
    EXPECT_EQ(rig.charger.identity(), power::ChargerIdentity::Confirmed);
    ASSERT_TRUE(
        rig.fitment.set(power_test::command(), BatteryFitted::Yes).has_value());
    EXPECT_EQ(rig.stored.value, BatteryFitted::Yes);
    EXPECT_EQ(rig.stored.source, platform::CommandSource::Http);
}

// uses-cert: stamp GOLD AFE4-B546-9876-682B
TEST(UnidentifiedCharger, AClosedBusIsStillBusUnavailable)
{
    Rig rig;
    rig.bus.inject({.refusedRead = kPartRegister,
                    .readError = PlatformError::NotPowered});
    expectUntouched(rig, "bus_unavailable");
}

// uses-cert: stamp GOLD 9E64-CF6D-F7D4-2A3A
TEST(UnidentifiedCharger, ALaterReadOfREG14KeepsTheStartsVerdict)
{
    Rig rig;
    rig.bus.inject({.refusedRead = kPartRegister,
                    .readError = PlatformError::Timeout});
    const auto report = rig.start();
    ASSERT_FALSE(report.has_value());
    rig.bus.inject({});
    const auto status = rig.charger.status();
    ASSERT_TRUE(status.has_value());
    rig.check.onStatus(status, diag_test::kLaterReadMs);
    diag_test::expectReading(rig.check, diag::Outcome::Failed,
                             "not_identified_read_charge_on");
    expectKeeperStopped(rig, report);
    EXPECT_EQ(rig.charger.identity(), power::ChargerIdentity::Confirmed);
    expectNoBatteryDeclarable(rig);
    expectOnlyChargeOffWrites(rig);
}

// uses-cert: stamp GOLD 5FE1-7E64-DF75-A37E
TEST(UnidentifiedCharger, ALaterConfigurationKeepsTheRefusal)
{
    Rig rig;
    rig.bus.inject({.refusedRead = kPartRegister,
                    .readError = PlatformError::Timeout});
    ASSERT_FALSE(rig.start().has_value());
    rig.bus.inject({});
    ASSERT_TRUE(rig.start().has_value());
    expectNoBatteryDeclarable(rig);
}

// uses-cert: stamp GOLD 6197-7E77-2E31-3957
TEST(UnidentifiedCharger, ABatteryIsNotDeclarableBeforeTheStart)
{
    Rig rig;
    ASSERT_TRUE(rig.charger.status().has_value());
    EXPECT_EQ(rig.charger.identity(), power::ChargerIdentity::Confirmed);
    expectNoBatteryDeclarable(rig);
}
