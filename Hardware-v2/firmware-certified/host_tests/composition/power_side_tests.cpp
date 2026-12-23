// uses-cert: stamp-file GOLD 2FBA-5436-3063-94BF
/// @file
/// Host tests of the power side that the start completes: nothing runs
/// before start(), an unsafe start-up keeps the domain off, a safe one lets
/// a command and the boot preset power it on.

#include <expected>

#include <gtest/gtest.h>

#include "commands/command_dispatcher.hpp"
#include "composition/power_side.hpp"
#include "fake_analog_preference.hpp"
#include "fake_battery_fitment.hpp"
#include "fake_gpio_pin.hpp"
#include "fake_i2c_bus.hpp"
#include "gate_rig.hpp"
#include "person_command.hpp"
#include "power/power_constants.hpp"
#include "power_chapter_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using power_test::kStart;

/// Outcome of a start-up whose charger did not answer.
const platform::PlatformResult<power::StartupReport> kBootFailed{
    std::unexpected(platform::PlatformError::Nack)};

/// What the start knows after a charger start-up that worked.
const composition::StartFacts kSafeStart{
    .charge = power::ChargeSafety::fromBoot(power::StartupReport{}),
    .guard = boot::GuardAction::ContinueBoot};

/// What the start knows after a charger start-up that failed.
const composition::StartFacts kUnsafeStart{
    .charge = power::ChargeSafety::fromBoot(kBootFailed),
    .guard = boot::GuardAction::ContinueBoot};

/// The chips and stores of the power side.
// uses-cert: stamp GOLD C2E3-5297-CD6E-4D36
struct PowerChips {
    // uses-cert: stamp GOLD FB89-69E7-C21C-6B88
    PowerChips() { alertPin.setInputLevel(core::PinLevel::High); }

    power_test::RecordingI2cBus chargerBus;
    platform_test::FakeI2cBus gaugeBus;
    platform_test::FakeGpioPin alertPin;
    power::Bq25896 charger{chargerBus};
    power::Max17048 gauge{gaugeBus};
    power::PowerAlert alert{alertPin};
};

/// The power side over the fake chips and the fake domain.
// uses-cert: stamp GOLD 083C-130C-6F20-FD0C
struct SideRig : PowerChips {
    /// True when the enable line of the analog domain is high.
    // uses-cert: stamp GOLD 212B-7883-5117-58AF
    [[nodiscard]] bool analogOn() const
    {
        return domain.enable.outputLevel() == core::PinLevel::High;
    }

    platform_test::FakePowerDomain domain;
    power_test::FakeBatteryFitment fitment;
    power_test::FakeAnalogPreference preference;
    commands::CommandDispatcher dispatcher;
    power::PowerSnapshotCell snapshot;
    composition::PowerSide side{
        composition::PowerParts{.charger = charger,
                                .gauge = gauge,
                                .alert = alert,
                                .fitment = fitment,
                                .gate = domain.gate,
                                .preference = preference,
                                .snapshot = snapshot},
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

// uses-cert: stamp GOLD 4F9A-39A0-DF33-7736
TEST(PowerSide, UnsafeStartKeepsTheDomainOff)
{
    SideRig rig;
    rig.side.start(kUnsafeStart);
    const auto status =
        rig.side.control().turnOn(power_test::command(), kStart);
    ASSERT_FALSE(status.has_value());
    EXPECT_EQ(status.error(), platform::PlatformError::NotPowered);
    EXPECT_FALSE(rig.analogOn());
}

// uses-cert: stamp GOLD 58F4-1D63-D42C-D067
TEST(PowerSide, SafeStartLetsACommandPowerOn)
{
    SideRig rig;
    rig.side.start(kSafeStart);
    EXPECT_TRUE(
        rig.side.control().turnOn(power_test::command(), kStart).has_value());
    EXPECT_TRUE(rig.analogOn());
}

// uses-cert: stamp GOLD B65C-D214-4DFB-05D1
TEST(PowerSide, TickReadsTheChargerAfterStart)
{
    SideRig rig;
    rig.side.start(kSafeStart);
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

// uses-cert: stamp GOLD 151C-C636-E029-A47D
TEST(PowerSide, TheObserversOfTheStartAreToldTheChargerReadings)
{
    SideRig rig;
    ChargerReadings readings;
    composition::StartFacts facts = kSafeStart;
    facts.observers.charger = &readings;

    rig.side.start(facts);
    rig.side.tick(kStart);

    EXPECT_EQ(readings.count, 1);
}

// uses-cert: stamp GOLD CAB8-7041-ED7F-BA43
TEST(PowerSide, StoredPreferencePowersOnAfterTheBootDelay)
{
    SideRig rig;
    rig.preference.value = power::AutoPreference::On;
    rig.side.start(kSafeStart);
    ASSERT_TRUE(rig.side.markBootComplete(kStart).has_value());
    rig.side.tick(kStart);
    EXPECT_FALSE(rig.analogOn());
    rig.side.tick(kStart + power::kAnalogAutoDelay);
    EXPECT_TRUE(rig.analogOn());
}

// uses-cert: stamp GOLD 68CF-84B4-55F8-2F26
TEST(PowerSide, PreferenceOffNeverPowersOn)
{
    SideRig rig;
    rig.side.start(kSafeStart);
    ASSERT_TRUE(rig.side.markBootComplete(kStart).has_value());
    rig.side.tick(kStart + power::kAnalogAutoDelay);
    EXPECT_FALSE(rig.analogOn());
}

// uses-cert: stamp GOLD 11CA-2362-8A0A-8C64
TEST(PowerSide, PublishesTheWholePowerStateOnEachTick)
{
    SideRig rig;
    EXPECT_FALSE(rig.side.snapshots().snapshot().has_value());
    rig.fitment.value = power::BatteryFitted::Yes;
    rig.side.start(kSafeStart);
    rig.side.tick(kStart);
    const auto seen = rig.side.snapshots().snapshot();
    ASSERT_TRUE(seen.has_value());
    EXPECT_EQ(seen->status.charger, power::ChargerHealth::Ok);
    EXPECT_EQ(seen->status.battery, power::BatteryFitted::Yes);
    EXPECT_EQ(seen->charge.battery, power::BatteryFitted::Yes);
    EXPECT_EQ(seen->charge.reason, power::ChargeHoldReason::None);
}
