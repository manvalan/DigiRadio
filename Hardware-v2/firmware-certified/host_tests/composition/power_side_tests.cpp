// uses-cert: stamp-file GOLD A96E-F295-340A-0574
/// @file
/// Host tests of the power side that the start completes: nothing runs
/// before start(), an unsafe start-up keeps the domain off, a safe one lets
/// a command and the boot preset power it on.

#include <expected>
#include <optional>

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
#include "power/gauged_battery_fitment.hpp"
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
// uses-cert: stamp GOLD 2036-91C4-E515-F99F
composition::StartFacts safeStart(composition_test::FakeCutoff& cutoff)
{
    return {.charge =
                power::ChargeSafety::fromBoot(power::StartupReport{}),
            .guard = boot::GuardAction::ContinueBoot,
            .cutoff = cutoff.ports()};
}

/// What the start knows after a charger start-up that failed.
// uses-cert: stamp GOLD 83C0-50F8-14AB-A5DB
composition::StartFacts unsafeStart(composition_test::FakeCutoff& cutoff)
{
    return {.charge = power::ChargeSafety::fromBoot(kBootFailed),
            .guard = boot::GuardAction::ContinueBoot,
            .cutoff = cutoff.ports()};
}

/// The chips and stores of the power side.
// uses-cert: stamp GOLD EB0B-E22C-5BF0-B24D
struct PowerChips {
    // uses-cert: stamp GOLD 4D13-2478-44BC-E372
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

/// What the charge follows, as the side reads it.
// uses-cert: stamp GOLD AE28-EFC8-E639-BB2F
struct SideStores {
    power_test::FakeBatteryFitment fitment;
    power_test::FakeCoreTemperature temperature;
    power_test::FakeFullChargeStore fullCharge;
    power::GaugeAtStart gaugeSeen;
    /// The declaration as main gives it: No until the gauge answered.
    power::GaugedBatteryFitment managed{fitment, gaugeSeen};
};

/// Keeps the charge decision of the last round.
// uses-cert: stamp GOLD 3CBF-9BBD-60FA-E225
class RoundRecorder final : public power::IPowerStatusObserver {
public:
    /// Keeps the decision; the status is not looked at.
    // uses-cert: stamp GOLD 1D9F-8CC2-E066-CA95
    void onRound([[maybe_unused]] const power::PowerStatus& status,
                 const power::ChargeDecision& charge) override
    {
        last = charge;
    }

    /// The decision of the last round, if any.
    std::optional<power::ChargeDecision> last;
};

/// Which declaration the charge of the rig follows.
enum class FitmentRead : std::uint8_t {
    /// The fake store, as set by the test.
    AsStored,
    /// Through the gauge guard, as in main.
    ThroughTheGauge,
};

/// The power side over the fake chips and the fake domain.
// uses-cert: stamp GOLD 585B-C285-531D-D5A0
struct SideRig : PowerChips {
    /// The rig, with the declaration as stored.
    SideRig() = default;

    /// The rig, with the declaration read as asked.
    // uses-cert: stamp GOLD E933-AA2B-5A60-7555
    explicit SideRig(FitmentRead read) : side{partsWith(read), dispatcher}
    {
    }

    /// The parts of the side over the chips and stores of the rig.
    // uses-cert: stamp GOLD A4CE-0640-0EAF-8299
    composition::PowerParts partsWith(FitmentRead read)
    {
        const power::IBatteryFitment& declared =
            read == FitmentRead::AsStored
                ? static_cast<const power::IBatteryFitment&>(stores.fitment)
                : stores.managed;
        return {.charger = charger,
                .limit = *power::ChargeLimit::make(power::kMaxCharge),
                .gauge = gauge,
                .alert = alert,
                .conditions = {declared, stores.temperature,
                               stores.fullCharge, stores.gaugeSeen},
                .gate = domain.gate,
                .preference = preference};
    }

    /// Puts a MAX17048 at 91 % on the bus.
    // uses-cert: stamp GOLD 8DF2-48EE-43F5-5451
    void addGauge()
    {
        gaugeWord(power::kRegVersion, {power_test::kVersionHighByte,
                                       power_test::kVersionLowByte});
        gaugeWord(power::kRegVcell, {power_test::kVcellHighByte,
                                     power_test::kVcellLowByte});
        gaugeWord(power::kRegSoc, {power_test::kSoc91HighByte, 0});
    }

    /// Sets one gauge register.
    // uses-cert: stamp GOLD 60A0-B0A3-CB61-81C0
    void gaugeWord(power::GaugeRegister reg, std::vector<std::uint8_t> bytes)
    {
        gaugeBus.setRegister(
            platform::kAddrMax17048, reg.value(), std::move(bytes));
    }

    /// True when the enable line of the analog domain is high.
    // uses-cert: stamp GOLD 7435-1040-8E66-B4F9
    [[nodiscard]] bool analogOn() const
    {
        return domain.enable.outputLevel() == core::PinLevel::High;
    }

    /// True when the charger has its charge enabled.
    // uses-cert: stamp GOLD 8966-2D92-7B0F-7D5C
    [[nodiscard]] bool charging()
    {
        return (chargerBus.byteAt(power::kRegPowerOnConfig) &
                power_test::kExpectedChargeEnableBit) != 0;
    }

    platform_test::FakePowerDomain domain;
    SideStores stores;
    power_test::FakeAnalogPreference preference;
    commands::CommandDispatcher dispatcher;
    composition::PowerSide side{partsWith(FitmentRead::AsStored),
                                dispatcher};
};

}  // namespace

// uses-cert: stamp GOLD A154-2515-6ED8-DB9F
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

// uses-cert: stamp GOLD 14BF-6B4F-1DBE-4D02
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

// uses-cert: stamp GOLD F0F2-5976-198A-0D2F
TEST(PowerSide, SafeStartLetsACommandPowerOn)
{
    SideRig rig;
    rig.side.start(safeStart(rig.cutoff));
    EXPECT_TRUE(
        rig.side.control().turnOn(power_test::command(), kStart).has_value());
    EXPECT_TRUE(rig.analogOn());
}

// uses-cert: stamp GOLD E2A2-7EF0-F16E-A77E
TEST(PowerSide, AHotDieHoldsTheChargeUntilItCools)
{
    SideRig rig;
    rig.stores.fitment.value = power::BatteryFitted::Yes;
    rig.stores.temperature.set(power_test::kAboveHotStop);
    rig.side.start(safeStart(rig.cutoff));
    rig.side.tick(kStart);
    EXPECT_FALSE(rig.charging());
    rig.stores.temperature.set(power_test::kBelowHotResume);
    rig.side.tick(kStart + power::kSafetyRetry);
    EXPECT_TRUE(rig.charging());
}

// uses-cert: stamp GOLD 26DA-154C-9AE2-F885
TEST(PowerSide, TickReadsTheChargerAfterStart)
{
    SideRig rig;
    rig.side.start(safeStart(rig.cutoff));
    rig.side.tick(kStart);
    EXPECT_FALSE(rig.chargerBus.reads().empty());
}

/// Counts the charger readings it is told.
// uses-cert: stamp GOLD ED2F-E608-76AB-A6DD
class ChargerReadings final : public power::IChargerObserver {
public:
    /// Readings told so far.
    int count = 0;

    // uses-cert: stamp GOLD 49A4-58B7-AEF1-DD12
    void onStatus(
        const platform::PlatformResult<power::ChargerStatus>& /*status*/,
        std::uint32_t /*nowMs*/) override
    {
        ++count;
    }
};

// uses-cert: stamp GOLD 692E-3942-8F27-B7F5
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

// uses-cert: stamp GOLD BF08-16FA-7B92-3DB3
TEST(PowerSide, ABoardWhoseGaugeNeverAnswersDoesNotCharge)
{
    SideRig rig;
    rig.stores.fitment.value = power::BatteryFitted::Yes;
    RoundRecorder rounds;
    composition::StartFacts facts = safeStart(rig.cutoff);
    facts.observers.status = &rounds;
    rig.side.start(facts);
    const core::Instant<core::ms> over{power::kGaugeStartWindow};
    rig.side.tick(over);
    rig.side.tick(over + power::kPowerPoll);
    EXPECT_EQ(rig.stores.gaugeSeen.state(),
              power::GaugeAtStartState::NeverSeen);
    EXPECT_FALSE(rig.charging());
    ASSERT_TRUE(rounds.last.has_value());
    EXPECT_EQ(rounds.last->reason, power::ChargeHoldReason::Unmanaged);
}

// uses-cert: stamp GOLD 5F1F-E426-691D-6DDF
TEST(PowerSide, ABoardWhoseGaugeAnswersIsSeen)
{
    SideRig rig;
    rig.addGauge();
    rig.side.start(safeStart(rig.cutoff));
    rig.side.tick(kStart);
    EXPECT_EQ(rig.stores.gaugeSeen.state(), power::GaugeAtStartState::Seen);
}

// uses-cert: stamp GOLD 9FC3-1A40-1110-B5AB
TEST(PowerSide, AGoodBoardChargesAsSoonAsItsGaugeIsSeen)
{
    // The round that first reads the gauge charges no more than the round
    // after it: the keeper runs before the reading. Never the window.
    SideRig rig{FitmentRead::ThroughTheGauge};
    rig.stores.fitment.value = power::BatteryFitted::Yes;
    rig.addGauge();
    rig.side.start(safeStart(rig.cutoff));
    rig.side.tick(kStart);
    ASSERT_EQ(rig.stores.gaugeSeen.state(), power::GaugeAtStartState::Seen);
    rig.side.tick(kStart + power::kPowerPoll);
    EXPECT_TRUE(rig.charging());
    static_assert(power::kPowerPoll < power::kGaugeStartWindow);
}

// uses-cert: stamp GOLD 0B2A-ECB8-84F1-35D9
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

// uses-cert: stamp GOLD 8A4E-348D-8D88-1E90
TEST(PowerSide, TheEndOfAChargeIsStoredAndTold)
{
    SideRig rig;
    rig.stores.fitment.value = power::BatteryFitted::Yes;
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
    EXPECT_EQ(rig.stores.fullCharge.writes, 1);
    EXPECT_EQ(cell.report()->charge.chargeLimit->value(),
              power_test::kExpectedLimitMv);
}

// uses-cert: stamp GOLD 2540-48FB-3F9A-742E
TEST(PowerSide, TheStoredFullChargeIsToldFromTheFirstRound)
{
    SideRig rig;
    rig.stores.fullCharge.value = power::FullCharge::make(
        power::StateOfCharge{power_test::kSoc91});
    power::PowerStatusCell cell;
    composition::StartFacts facts = safeStart(rig.cutoff);
    facts.observers.status = &cell;
    facts.observers.full = &cell;
    rig.side.start(facts);
    rig.side.tick(kStart);
    EXPECT_EQ(cell.report()->full, rig.stores.fullCharge.value);
}

// uses-cert: stamp GOLD AF30-EFCE-16F8-6B49
TEST(PowerSide, PreferenceOffNeverPowersOn)
{
    SideRig rig;
    rig.side.start(safeStart(rig.cutoff));
    ASSERT_TRUE(rig.side.markBootComplete(kStart).has_value());
    rig.side.tick(kStart + power::kAnalogAutoDelay);
    EXPECT_FALSE(rig.analogOn());
}
