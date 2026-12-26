// uses-cert: stamp-file GOLD 52B1-65BF-6D6A-CAE4
/// @file
/// Host tests of the low battery on the power side: a falling gauge, mute
/// before the analog off, the cases without action, the refused power-on.

#include <gtest/gtest.h>

#include "../recovery_shell/board_fakes.hpp"
#include "../sound_hold_fake.hpp"
#include "commands/command_dispatcher.hpp"
#include "composition/power_side.hpp"
#include "cutoff_fakes.hpp"
#include "battery_test_constants.hpp"
#include "fake_analog_preference.hpp"
#include "fake_battery_fitment.hpp"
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
#include "recovery/install_preconditions.hpp"
#include "recovery_shell/flash_busy_state.hpp"
#include "recovery_shell/install_lock.hpp"
#include "recording_i2c_bus.hpp"
#include "sleep_fakes.hpp"
#include "svc/sleep_runner.hpp"

namespace {

using platform::PlatformError;
using power::BatteryState;
using power_test::GaugeWord;
using power_test::kOneSecond;

/// The chips the side reads.
// uses-cert: stamp GOLD 3438-B295-D082-B6DF
struct Chips {
    // uses-cert: stamp GOLD F6DA-139B-5E52-23E2
    Chips() { alertPin.setInputLevel(core::PinLevel::High); }

    power_test::RecordingI2cBus chargerBus;
    platform_test::FakeI2cBus gaugeBus;
    platform_test::FakeGpioPin alertPin;
    power::Bq25896 charger{chargerBus};
    power::Max17048 gauge{gaugeBus};
    power::PowerAlert alert{alertPin};
};

/// The stores and the command layer of the side.
// uses-cert: stamp GOLD 6300-E3E0-9D15-C9D9
struct Stores {
    power_test::FakeBatteryFitment fitment;
    power_test::FakeAnalogPreference preference;
    power_test::FakeCoreTemperature temperature;
    power_test::FakeFullChargeStore fullCharge;
    commands::CommandDispatcher dispatcher;
    /// The chosen volume, read by a sleep.
    station_test::FakeKeyValueStore store;
    svc::PlaybackMemory memory{store};
};

/// What the low battery acts on and where it publishes.
// uses-cert: stamp GOLD 4FB0-A3FD-E756-3A4E
struct Watched {
    composition_test::FakeCutoff cutoff;
    power::PowerStatusCell cell;
};

/// The power side on the battery alone, ticked once a second.
// uses-cert: stamp GOLD 0DB9-9F2F-7B13-C461
struct BatteryRig {
    // uses-cert: stamp GOLD 1377-C9B6-AD1D-D799
    BatteryRig()
    {
        watched.cutoff.standby.enable = &domain.enable;
        word(power::kRegVersion,
             {power_test::kVersionHighByte, power_test::kVersionLowByte});
        cellReads(power_test::kVcellHealthy, power_test::kSocHealthy);
    }

    // uses-cert: stamp GOLD 3076-CF32-1E84-7175
    void word(power::GaugeRegister reg, const GaugeWord& value)
    {
        chips.gaugeBus.setRegister(platform::kAddrMax17048, reg.value(),
                                   {value.high, value.low});
    }

    // uses-cert: stamp GOLD CB5C-C051-D936-1391
    void cellReads(const GaugeWord& vcell, const GaugeWord& soc)
    {
        word(power::kRegVcell, vcell);
        word(power::kRegSoc, soc);
    }

    // uses-cert: stamp GOLD E970-C73A-3A83-7DE8
    void plugUsb()
    {
        chips.chargerBus.setByte(power::kRegInputAdc,
                                 power::kVbusGoodBit.value());
    }

    // uses-cert: stamp GOLD F3AB-6911-03DF-2C19
    void start()
    {
        composition::StartFacts facts{
            .charge =
                power::ChargeSafety::fromBoot(power::StartupReport{}),
            .guard = boot::GuardAction::ContinueBoot,
            .cutoff = watched.cutoff.ports()};
        facts.observers.battery = &watched.cell;
        facts.observers.status = &watched.cell;
        side.start(facts);
    }

    // uses-cert: stamp GOLD BAF9-EE5E-5C22-0E8B
    platform::PlatformStatus turnOn()
    {
        return side.control().turnOn(power_test::command(), now);
    }

    // uses-cert: stamp GOLD 01F6-812E-03B8-77EE
    void run(int seconds)
    {
        for (int second = 0; second < seconds; ++second) {
            side.tick(now);
            now = now + kOneSecond;
        }
    }

    // uses-cert: stamp GOLD C721-9AB6-E3A2-28FE
    void runWithGaugeFailing(PlatformError error)
    {
        for (int second = 0; second < power_test::kSecondsLong; ++second) {
            chips.gaugeBus.failNext(error);
            run(1);
        }
    }

    // uses-cert: stamp GOLD 0455-3979-5A21-80AA
    [[nodiscard]] bool analogOn() const
    {
        return domain.enable.outputLevel() == core::PinLevel::High;
    }

    // uses-cert: stamp GOLD 21AC-D5ED-F1EF-C4C6
    [[nodiscard]] BatteryState state() const
    {
        return watched.cell.report().value().battery;
    }

    Chips chips;
    platform_test::FakePowerDomain domain;
    Stores stores;
    Watched watched;
    power::GaugeAtStart gaugeSeen;
    composition::PowerSide side{
        composition::PowerParts{.charger = chips.charger,
                                .limit = *power::ChargeLimit::make(
                                    power::kMaxCharge),
                                .gauge = chips.gauge,
                                .alert = chips.alert,
                                .conditions = {stores.fitment,
                                               stores.temperature,
                                               stores.fullCharge, gaugeSeen},
                                .gate = domain.gate,
                                .preference = stores.preference},
        stores.dispatcher};
    core::Instant<core::ms> now{power_test::kStart};
};

/// Starts the side with the analog on over a healthy cell.
// uses-cert: stamp GOLD 19D2-1FD3-E209-2075
void powerOn(BatteryRig& rig)
{
    rig.start();
    ASSERT_TRUE(rig.turnOn().has_value());
    rig.run(1);
}

/// Lets the cell fall to critical and runs well past the debounce.
// uses-cert: stamp GOLD 2977-A347-287E-1050
void fallToCritical(BatteryRig& rig)
{
    rig.cellReads(power_test::kVcellCritical, power_test::kSocHealthy);
    rig.run(power_test::kSecondsLong);
}

/// Expects a domain left on and nothing muted.
// uses-cert: stamp GOLD 81BD-EB9E-6295-CC0B
void expectUntouched(const BatteryRig& rig)
{
    EXPECT_TRUE(rig.analogOn());
    EXPECT_EQ(rig.watched.cutoff.standby.entries, 0);
}

/// The side cut off through the real busy flash, as the board wires it,
/// with the lock of the installer on the same gate.
// uses-cert: stamp GOLD 4299-AC56-0A57-E147
struct InstallRig : BatteryRig {
    recovery_shell::SlotClaim claim;
    recovery_shell::InstallLock lock{domain.gate, claim};
    recovery_shell::FlashBusyState busy{watched.cutoff.update, claim};

    /// Starts the side over the busy flash.
    // uses-cert: stamp GOLD F4DB-B36D-0599-449D
    void startBusy()
    {
        composition::StartFacts facts{
            .charge =
                power::ChargeSafety::fromBoot(power::StartupReport{}),
            .guard = boot::GuardAction::ContinueBoot,
            .cutoff = {watched.cutoff.standby, busy, watched.cutoff.desk,
                       watched.cutoff.asleep}};
        facts.observers.battery = &watched.cell;
        facts.observers.status = &watched.cell;
        side.start(facts);
    }
};

/// Starts the busy side with the analog on over a healthy cell.
// uses-cert: stamp GOLD 93BE-6663-62E1-C227
void powerOnBusy(InstallRig& rig)
{
    rig.startBusy();
    ASSERT_TRUE(rig.turnOn().has_value());
    rig.run(1);
}

}  // namespace

// uses-cert: stamp GOLD DFC4-C971-38F1-7D78
TEST(BatteryCutoff, MutesThenShutsTheAnalogAfterThirtySeconds)
{
    BatteryRig rig;
    powerOn(rig);
    rig.cellReads(power_test::kVcellCritical, power_test::kSocHealthy);
    rig.run(power_test::kSecondsBefore);
    expectUntouched(rig);
    rig.run(1);
    EXPECT_FALSE(rig.analogOn());
    EXPECT_EQ(rig.watched.cutoff.standby.entries, 1);
    EXPECT_EQ(rig.watched.cutoff.standby.entriesWhilePowered, 1);
    EXPECT_EQ(rig.state(), BatteryState::Critical);
}

// uses-cert: stamp GOLD 33A2-8163-1F28-CF36
TEST(BatteryCutoff, ActsOnTheChargeAlone)
{
    BatteryRig rig;
    powerOn(rig);
    rig.cellReads(power_test::kVcellHealthy, power_test::kSocCritical);
    rig.run(power_test::kSecondsLong);
    EXPECT_FALSE(rig.analogOn());
}

// uses-cert: stamp GOLD 3CE8-6DAA-4729-8458
TEST(BatteryCutoff, OnlyWarnsWhenLow)
{
    BatteryRig rig;
    powerOn(rig);
    rig.cellReads(power_test::kVcellLow, power_test::kSocHealthy);
    rig.run(power_test::kSecondsLong);
    expectUntouched(rig);
    EXPECT_EQ(rig.state(), BatteryState::Low);
    EXPECT_TRUE(rig.turnOn().has_value());
}

// uses-cert: stamp GOLD D6E5-15B4-172D-CC2E
TEST(BatteryCutoff, IgnoresADipOfTwentyNineSeconds)
{
    BatteryRig rig;
    powerOn(rig);
    rig.cellReads(power_test::kVcellCritical, power_test::kSocHealthy);
    rig.run(power_test::kSecondsShort);
    rig.cellReads(power_test::kVcellHealthy, power_test::kSocHealthy);
    rig.run(power_test::kSecondsLong);
    expectUntouched(rig);
}

// uses-cert: stamp GOLD F59D-1E32-0FFA-4664
TEST(BatteryCutoff, NeverActsWithUsb)
{
    BatteryRig rig;
    rig.plugUsb();
    powerOn(rig);
    fallToCritical(rig);
    expectUntouched(rig);
    EXPECT_EQ(rig.state(), BatteryState::Normal);
}

// uses-cert: stamp GOLD A986-AE24-DCF7-E992
TEST(BatteryCutoff, HoldsTheSoundWithTheStandby)
{
    BatteryRig rig;
    powerOn(rig);
    ASSERT_FALSE(rig.watched.cutoff.asleep.held);
    fallToCritical(rig);

    EXPECT_TRUE(rig.watched.cutoff.asleep.held);
}

// uses-cert: stamp GOLD F0F6-0D5D-D161-0AF1
TEST(BatteryCutoff, CancelsTheSleepTimer)
{
    BatteryRig rig;
    powerOn(rig);
    auto& fakes = rig.watched.cutoff;
    svc_test::FakeSleepBoard board{};
    svc_test::FakeSleepEnd end{board};
    svc::SleepOutput output{board, board, board,
                            rig.stores.memory};
    hold_test::FakeSoundHold fading;
    svc::SleepRunner sleep{fakes.desk, output, end, fading};
    ASSERT_TRUE(fakes.desk.request(svc::SleepStart{svc_test::kTwoMinutes}));
    sleep.tick(rig.now);
    ASSERT_EQ(fakes.desk.status().phase, svc::SleepPhase::Running);
    fallToCritical(rig);
    ASSERT_FALSE(rig.analogOn());
    sleep.tick(rig.now);
    EXPECT_EQ(fakes.desk.status().phase, svc::SleepPhase::Idle);
    sleep.tick(rig.now + svc_test::kTwoMinutesMs);

    EXPECT_EQ(board.state().log, std::vector<svc_test::Command>{});
}

// A gauge that does not acknowledge its probe is Absent.
// uses-cert: stamp GOLD F428-771E-BD76-C25B
TEST(BatteryCutoff, NeverActsWithoutAGauge)
{
    BatteryRig rig;
    powerOn(rig);
    rig.cellReads(power_test::kVcellCritical, power_test::kSocHealthy);
    rig.runWithGaugeFailing(PlatformError::Nack);
    expectUntouched(rig);
    EXPECT_EQ(rig.state(), BatteryState::Unknown);
    EXPECT_EQ(rig.watched.cell.latest().gauge,
              power::GaugePresence::Absent);
}

// uses-cert: stamp GOLD D4D4-3B63-B13C-A840
TEST(BatteryCutoff, NeverActsWhileTheInputCannotBeRead)
{
    BatteryRig rig;
    powerOn(rig);
    rig.chips.chargerBus.inject({.refusedRead = power::kRegInputAdc});
    fallToCritical(rig);
    expectUntouched(rig);
    EXPECT_EQ(rig.state(), BatteryState::Unknown);
}

// uses-cert: stamp GOLD 52B7-5381-C34E-DDC3
TEST(BatteryCutoff, NeverActsWhileTheGaugeFails)
{
    BatteryRig rig;
    powerOn(rig);
    rig.cellReads(power_test::kVcellCritical, power_test::kSocHealthy);
    rig.runWithGaugeFailing(PlatformError::Timeout);
    expectUntouched(rig);
    EXPECT_EQ(rig.state(), BatteryState::Unknown);
}

// uses-cert: stamp GOLD 1460-5C3E-1F8D-1126
TEST(BatteryCutoff, WaitsForTheUpdateToEnd)
{
    BatteryRig rig;
    powerOn(rig);
    rig.watched.cutoff.update.running = true;
    fallToCritical(rig);
    expectUntouched(rig);
    rig.watched.cutoff.update.running = false;
    rig.run(1);
    EXPECT_FALSE(rig.analogOn());
}

// uses-cert: stamp GOLD 4F82-8BC7-8692-25AE
TEST(BatteryCutoff, RefusesThePowerOnWhileCriticalWithoutUsb)
{
    BatteryRig rig;
    powerOn(rig);
    fallToCritical(rig);
    const auto refused = rig.turnOn();
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.error(), PlatformError::BatteryCritical);
    EXPECT_EQ(rig.side.control().state(rig.now).lastRefusal,
              power::Refusal::BatteryCritical);
    EXPECT_FALSE(rig.analogOn());
}

// uses-cert: stamp GOLD 4F5A-9041-626B-FCFB
TEST(BatteryCutoff, AllowsThePowerOnAgainWithUsb)
{
    BatteryRig rig;
    powerOn(rig);
    fallToCritical(rig);
    rig.plugUsb();
    rig.run(1);
    EXPECT_TRUE(rig.turnOn().has_value());
    rig.run(power_test::kSecondsLong);
    EXPECT_TRUE(rig.analogOn());
}

// uses-cert: stamp GOLD 1D57-BC51-90E4-F66B
TEST(BatteryCutoff, HoldsTheStoredPreferenceUntilUsb)
{
    BatteryRig rig;
    rig.stores.preference.value = power::AutoPreference::On;
    rig.start();
    fallToCritical(rig);
    ASSERT_TRUE(rig.side.markBootComplete(rig.now).has_value());
    rig.run(power_test::kSecondsLong);
    EXPECT_FALSE(rig.analogOn());
    rig.plugUsb();
    rig.run(power_test::kSecondsShort);
    EXPECT_TRUE(rig.analogOn());
}

// A round that cannot read does not lift the hold of a critical cell.
// uses-cert: stamp GOLD B5E6-92EB-976F-7D38
TEST(BatteryCutoff, KeepsTheHoldOnARoundThatCannotRead)
{
    BatteryRig rig;
    powerOn(rig);
    fallToCritical(rig);
    rig.chips.gaugeBus.failNext(PlatformError::Timeout);
    rig.run(1);
    ASSERT_EQ(rig.state(), BatteryState::Unknown);
    EXPECT_EQ(rig.turnOn().error(), PlatformError::BatteryCritical);
    rig.chips.chargerBus.inject({.refusedRead = power::kRegInputAdc});
    rig.run(1);
    EXPECT_EQ(rig.turnOn().error(), PlatformError::BatteryCritical);
    EXPECT_FALSE(rig.analogOn());
}

// USB present lifts the hold even while the gauge cannot be read.
// uses-cert: stamp GOLD 7D01-3E65-F3A8-DFB9
TEST(BatteryCutoff, UsbLiftsTheHoldWithoutAGaugeReading)
{
    BatteryRig rig;
    powerOn(rig);
    fallToCritical(rig);
    rig.plugUsb();
    rig.chips.gaugeBus.failNext(PlatformError::Timeout);
    rig.run(1);
    EXPECT_TRUE(rig.turnOn().has_value());
}

// The latch keeps its holds until a valid reading.
// uses-cert: stamp GOLD 2F74-2CD3-9D6C-BC89
TEST(BatteryLatch, AnUnreadRoundChangesNoHold)
{
    power::BatteryLatch latch;
    latch.note(BatteryState::Unknown);
    EXPECT_FALSE(latch.holdsUpdate());
    latch.note(BatteryState::Low);
    latch.note(BatteryState::Unknown);
    EXPECT_TRUE(latch.holdsUpdate());
    EXPECT_FALSE(latch.holdsAnalog());
    latch.note(BatteryState::Critical);
    latch.note(BatteryState::Unknown);
    EXPECT_TRUE(latch.holdsAnalog());
    latch.note(BatteryState::Low);
    EXPECT_FALSE(latch.holdsAnalog());
    latch.note(BatteryState::Normal);
    EXPECT_FALSE(latch.holdsUpdate());
}

// The download of the installer holds no slot and locks no gate: the analog
// may be on. The cut-off waits for the end of the window, then acts.
// uses-cert: stamp GOLD C2F4-D85C-934E-EA7C
TEST(BatteryCutoffInstall, WaitsForTheEndOfTheDownloadThenCutsTheAnalog)
{
    InstallRig rig;
    powerOnBusy(rig);
    rig.lock.announce();
    fallToCritical(rig);
    expectUntouched(rig);
    EXPECT_EQ(rig.state(), BatteryState::Critical);
    rig.lock.withdraw();
    rig.run(1);
    EXPECT_FALSE(rig.analogOn());
    EXPECT_EQ(rig.watched.cutoff.standby.entries, 1);
}

// While the installer writes, the analog is already off. A critical cell
// takes nothing from the installer: its claim and its lock stay.
// uses-cert: stamp GOLD 4CEA-4E9F-973D-209B
TEST(BatteryCutoffInstall, LeavesTheWritingInstallerAlone)
{
    InstallRig rig;
    rig.startBusy();
    rig.lock.take();
    fallToCritical(rig);
    EXPECT_EQ(rig.state(), BatteryState::Critical);
    EXPECT_EQ(rig.claim.holder(), recovery_shell::FlashUser::Installer);
    EXPECT_TRUE(rig.domain.gate.otaLocked());
    EXPECT_EQ(rig.watched.cutoff.standby.entries, 0);
}

// The next look of the installer at the board refuses a critical cell, so
// an installation not yet writing does not start to.
// uses-cert: stamp GOLD 386C-32DB-CB4E-6C0F
TEST(BatteryCutoffInstall, TellsTheInstallerThePowerIsLow)
{
    InstallRig rig;
    rig.startBusy();
    fallToCritical(rig);
    const recovery_shell_test::FakeImageState image;
    const recovery_shell_test::FakeWifi wifi;
    const recovery_shell_test::FakeControl control;
    const recovery_shell::BoardInstallFacts facts{
        {image, wifi, control, rig.watched.cell, rig.domain.gate, rig.lock}};
    const auto passed =
        recovery::InstallPreconditions::checkBoard(facts.board());
    ASSERT_FALSE(passed.has_value());
    EXPECT_EQ(passed.error(), recovery::InstallRefusal::PowerLow);
}
