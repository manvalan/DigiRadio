// uses-cert: stamp-file GOLD 362E-1050-7627-9E46
/// @file
/// Host tests of the power side that the start completes: nothing runs
/// before start(), an unsafe start-up keeps the domain off, a safe one lets
/// a command and the boot preset power it on.

#include <expected>

#include <gtest/gtest.h>

#include "commands/command_dispatcher.hpp"
#include "composition/power_side.hpp"
#include "cutoff_fakes.hpp"
#include "fake_analog_preference.hpp"
#include "fake_battery_fitment.hpp"
#include "battery_management_test_constants.hpp"
#include "fake_core_temperature.hpp"
#include "fake_full_charge_store.hpp"
#include "fake_gpio_pin.hpp"
#include "fake_i2c_bus.hpp"
#include "gate_rig.hpp"
#include "person_command.hpp"
#include "platform/board_constants.hpp"
#include "power/max17048_registers.hpp"
#include "power/power_constants.hpp"
#include "power/power_status_cell.hpp"
#include "power_chapter_test_constants.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using power_test::kStart;

/// Outcome of a start-up whose charger did not answer.
const platform::PlatformResult<power::StartupReport> kBootFailed{
    std::unexpected(platform::PlatformError::Nack)};

/// What the start knows after a charger start-up that worked.
// uses-cert: stamp GOLD 3D24-B56A-589D-402B
composition::StartFacts safeStart(composition_test::FakeCutoff& cutoff)
{
    return {.charge =
                power::ChargeSafety::fromBoot(power::StartupReport{}),
            .guard = boot::GuardAction::ContinueBoot,
            .cutoff = cutoff.ports()};
}

/// What the start knows after a charger start-up that failed.
// uses-cert: stamp GOLD 36CE-BFCE-45E3-C946
composition::StartFacts unsafeStart(composition_test::FakeCutoff& cutoff)
{
    return {.charge = power::ChargeSafety::fromBoot(kBootFailed),
            .guard = boot::GuardAction::ContinueBoot,
            .cutoff = cutoff.ports()};
}

/// The chips and stores of the power side.
// uses-cert: stamp GOLD C528-789B-340D-0D68
struct PowerChips {
    // uses-cert: stamp GOLD FB89-69E7-C21C-6B88
    PowerChips() { alertPin.setInputLevel(core::PinLevel::High); }

    power_test::RecordingI2cBus chargerBus;
    platform_test::FakeI2cBus gaugeBus;
    platform_test::FakeGpioPin alertPin;
    power::Bq25896 charger{chargerBus};
    power::Max17048 gauge{gaugeBus};
    power::PowerAlert alert{alertPin};
    /// What the battery cut-off acts on; no test here lowers the cell.
    composition_test::FakeCutoff cutoff;
};

/// The power side over the fake chips and the fake domain.
// uses-cert: stamp GOLD ACB4-E010-0262-7617
struct SideRig : PowerChips {
    /// Puts a MAX17048 at 91 % on the bus.
    // uses-cert: stamp GOLD F737-7EA8-64A1-D94C
    void addGauge()
    {
        gaugeWord(power::kRegVersion, {power_test::kVersionHighByte,
                                       power_test::kVersionLowByte});
        gaugeWord(power::kRegVcell, {power_test::kVcellHighByte,
                                     power_test::kVcellLowByte});
        gaugeWord(power::kRegSoc, {power_test::kSoc91HighByte, 0});
    }

    /// Sets one gauge register.
    // uses-cert: stamp GOLD 180F-2A04-FDC2-FDC3
    void gaugeWord(power::GaugeRegister reg, std::vector<std::uint8_t> bytes)
    {
        gaugeBus.setRegister(
            platform::kAddrMax17048, reg.value(), std::move(bytes));
    }

    /// True when the enable line of the analog domain is high.
    // uses-cert: stamp GOLD 212B-7883-5117-58AF
    [[nodiscard]] bool analogOn() const
    {
        return domain.enable.outputLevel() == core::PinLevel::High;
    }

    /// True when the charger has its charge enabled.
    // uses-cert: stamp GOLD 8612-5B89-9B2D-05AE
    [[nodiscard]] bool charging()
    {
        return (chargerBus.byteAt(power::kRegPowerOnConfig) &
                power_test::kExpectedChargeEnableBit) != 0;
    }

    platform_test::FakePowerDomain domain;
    power_test::FakeBatteryFitment fitment;
    power_test::FakeAnalogPreference preference;
    power_test::FakeCoreTemperature temperature;
    power_test::FakeFullChargeStore fullCharge;
    commands::CommandDispatcher dispatcher;
    composition::PowerSide side{
        composition::PowerParts{.charger = charger,
                                .limit = *power::ChargeLimit::make(
                                    power::kMaxCharge),
                                .gauge = gauge,
                                .alert = alert,
                                .conditions = {fitment, temperature,
                                               fullCharge},
                                .gate = domain.gate,
                                .preference = preference},
        dispatcher};
};

}  // namespace

// uses-cert: stamp GOLD 36D0-A101-8F94-B194
TEST(PowerSide, NothingRunsBeforeStart)
{
    SideRig rig;
    rig.side.tick(kStart);
    EXPECT_TRUE(rig.chargerBus.reads().empty());
    EXPECT_FALSE(rig.side.markBootComplete(kStart).has_value());
    EXPECT_FALSE(
        rig.side.control().turnOn(power_test::command(), kStart).has_value());
    EXPECT_FALSE(rig.analogOn());
}

// uses-cert: stamp GOLD F1BC-CE25-4FCD-B0D3
TEST(PowerSide, UnsafeStartKeepsTheDomainOff)
{
    SideRig rig;
    rig.side.start(unsafeStart(rig.cutoff));
    const auto status =
        rig.side.control().turnOn(power_test::command(), kStart);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), platform::PlatformError::NotPowered);
    EXPECT_FALSE(rig.analogOn());
}

// uses-cert: stamp GOLD 288A-A81F-B5EB-5028
TEST(PowerSide, SafeStartLetsACommandPowerOn)
{
    SideRig rig;
    rig.side.start(safeStart(rig.cutoff));
    EXPECT_TRUE(
        rig.side.control().turnOn(power_test::command(), kStart).has_value());
    EXPECT_TRUE(rig.analogOn());
}

// uses-cert: stamp GOLD 82EE-2415-B334-EE2A
TEST(PowerSide, AHotDieHoldsTheChargeUntilItCools)
{
    SideRig rig;
    rig.fitment.value = power::BatteryFitted::Yes;
    rig.temperature.set(power_test::kAboveHotStop);
    rig.side.start(safeStart(rig.cutoff));
    rig.side.tick(kStart);
    EXPECT_FALSE(rig.charging());
    rig.temperature.set(power_test::kBelowHotResume);
    rig.side.tick(kStart + power::kSafetyRetry);
    EXPECT_TRUE(rig.charging());
}

// uses-cert: stamp GOLD 35FE-F33F-D401-2763
TEST(PowerSide, TickReadsTheChargerAfterStart)
{
    SideRig rig;
    rig.side.start(safeStart(rig.cutoff));
    rig.side.tick(kStart);
    EXPECT_FALSE(rig.chargerBus.reads().empty());
}

/// Counts the charger readings it is told.
// uses-cert: stamp GOLD C853-ED70-D232-6252
class ChargerReadings final : public power::IChargerObserver {
public:
    /// Readings told so far.
    int count = 0;

    // uses-cert: stamp GOLD FB37-0414-E50B-5CE1
    void onStatus(
        const platform::PlatformResult<power::ChargerStatus>& /*status*/,
        std::uint32_t /*nowMs*/) override
    {
        ++count;
    }
};

// uses-cert: stamp GOLD 6F85-65BC-F460-BC57
TEST(PowerSide, TheObserversOfTheStartAreToldTheChargerReadings)
{
    SideRig rig;
    ChargerReadings readings;
    composition::StartFacts facts = safeStart(rig.cutoff);
    facts.observers.charger = &readings;

    rig.side.start(facts);
    rig.side.tick(kStart);

    EXPECT_EQ(readings.count, 1);
}

// uses-cert: stamp GOLD 44EF-31A4-3D4B-3889
TEST(PowerSide, StoredPreferencePowersOnAfterTheBootDelay)
{
    SideRig rig;
    rig.preference.value = power::AutoPreference::On;
    rig.side.start(safeStart(rig.cutoff));
    ASSERT_TRUE(rig.side.markBootComplete(kStart).has_value());
    rig.side.tick(kStart);
    EXPECT_FALSE(rig.analogOn());
    rig.side.tick(kStart + power::kAnalogAutoDelay);
    EXPECT_TRUE(rig.analogOn());
}

// uses-cert: stamp GOLD 475A-59E8-27BA-9572
TEST(PowerSide, TheEndOfAChargeIsStoredAndTold)
{
    SideRig rig;
    rig.fitment.value = power::BatteryFitted::Yes;
    rig.addGauge();
    power::PowerStatusCell cell;
    composition::StartFacts facts = safeStart(rig.cutoff);
    facts.observers.status = &cell;
    facts.observers.full = &cell;
    ASSERT_TRUE(rig.charger.configureSafeCharge(
        *power::ChargeLimit::make(power::kMaxCharge)));
    rig.side.start(facts);
    rig.chargerBus.setByte(power::kRegStatus, power_test::kAdapterFastByte);
    rig.side.tick(kStart);
    EXPECT_FALSE(cell.report()->full.has_value());
    rig.chargerBus.setByte(power::kRegStatus, power_test::kAdapterDoneByte);
    rig.side.tick(kStart + power::kSafetyRetry);
    ASSERT_TRUE(cell.report()->full.has_value());
    EXPECT_EQ(rig.fullCharge.writes, 1);
    EXPECT_EQ(cell.report()->charge.chargeLimit->value(),
              power_test::kExpectedLimitMv);
}

// uses-cert: stamp GOLD A02A-E0DC-A69E-82A6
TEST(PowerSide, TheStoredFullChargeIsToldFromTheFirstRound)
{
    SideRig rig;
    rig.fullCharge.value = power::FullCharge::make(
        power::StateOfCharge{power_test::kSoc91});
    power::PowerStatusCell cell;
    composition::StartFacts facts = safeStart(rig.cutoff);
    facts.observers.status = &cell;
    facts.observers.full = &cell;
    rig.side.start(facts);
    rig.side.tick(kStart);
    EXPECT_EQ(cell.report()->full, rig.fullCharge.value);
}

// uses-cert: stamp GOLD 8CA3-C86F-EC32-117C
TEST(PowerSide, PreferenceOffNeverPowersOn)
{
    SideRig rig;
    rig.side.start(safeStart(rig.cutoff));
    ASSERT_TRUE(rig.side.markBootComplete(kStart).has_value());
    rig.side.tick(kStart + power::kAnalogAutoDelay);
    EXPECT_FALSE(rig.analogOn());
}
