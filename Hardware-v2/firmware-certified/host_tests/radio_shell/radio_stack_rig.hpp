// uses-cert: stamp-file GOLD 07CC-336F-07E3-7C5C
/// @file
/// A RadioStack over fakes of the board.
#pragma once

#include "../boot_shell/fake_timing_apis.hpp"
#include "../platform_core/fake_gpio_pin.hpp"
#include "../platform_core/fake_spi_host_api.hpp"
#include "../radio_core/fake_antenna_store.hpp"
#include "fake_analog_state.hpp"
#include "fake_radio_signals.hpp"
#include "fake_rtos_tick_api.hpp"
#include "../radio_core/fake_af_store.hpp"
#include "../radio_core/fake_radio_use.hpp"
#include "../radio_core/fake_u3_store.hpp"
#include "../radio_core/fake_xtal_stores.hpp"
#include "platform/shared_spi_bus.hpp"
#include "platform/spi_constants.hpp"
#include "radio/boot_constants.hpp"
#include "radio_shell/radio_board_constants.hpp"
#include "radio_shell/radio_stack.hpp"
#include "radio_shell/radio_task_constants.hpp"
#include "store_chip_api.hpp"

namespace radio_shell_test {

/// A tick of one millisecond.
constexpr std::uint32_t kRigTickMs = 1;

/// Stop condition the test sets.
// uses-cert: stamp GOLD 13C8-11A0-938C-A43D
class SetRun final : public boot::IRunCondition {
public:
    /// What the test set.
    // uses-cert: stamp GOLD 961B-86FD-4423-8A7A
    [[nodiscard]] bool keepRunning() const override { return running; }

    /// Whether the loop goes on.
    bool running = true;
};

/// The supply of the radio rig, as the owner of the bus sees it.
// uses-cert: stamp GOLD 1DA1-0D2F-982C-2A82
class RigPower final : public platform::IPowerEpochSource {
public:
    /// Over the analog side the test switches.
    // uses-cert: stamp GOLD B2DF-C69A-7379-489C
    explicit RigPower(const SetAnalog& analog) : analog_(analog) {}

    /// What the test set.
    // uses-cert: stamp GOLD 38F4-0ADB-D78D-9DFB
    [[nodiscard]] bool analogOn() const override { return analog_.on; }

    /// The power-ons the test counted.
    // uses-cert: stamp GOLD 1F60-B7F2-6C92-F6F4
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return analog_.cycles;
    }

private:
    const SetAnalog& analog_;
};

/// The shared SPI host over its fake driver.
// uses-cert: stamp GOLD 1CCB-3B60-D822-11E3
struct RigSpi {
    /// Over the analog side the test switches.
    // uses-cert: stamp GOLD CAFE-CA6F-8A00-DC20
    explicit RigSpi(const SetAnalog& analog) : power(analog) {}

    /// Driver of the host.
    platform_test::FakeSpiHostApi host;
    /// Supply seen by the owner of the host.
    RigPower power;
    /// Owner of the host.
    platform::SharedSpiBus bus{
        {host, power},
        {platform::kSpiAudioPins,
         {radio_shell::kRadioSpiDevice, radio_shell::kRadioSpiDevice}}};
    /// SPI device of the tuner.
    platform::SharedSpiDevice device{bus, platform::SpiAudioChip::Tuner};
};

/// Fakes of the lines of the chip and of the flash.
// uses-cert: stamp GOLD 757E-10D1-1A28-433A
struct RigBoard {
    /// Analog side, off until the test powers it.
    SetAnalog analog;
    /// RSTB.
    platform_test::FakeGpioPin rstb;
    /// SMODE.
    platform_test::FakeGpioPin smode;
    /// INTB.
    platform_test::FakeGpioPin intb;
    /// The shared SPI host with the device of the tuner.
    RigSpi spi{analog};
    /// Flash with the image store.
    StoreChipApi flash;
    /// The image file on U3, not mounted.
    radio_test::FakeU3Store u3;
};

/// Fakes of time and tasks.
// uses-cert: stamp GOLD BA61-2984-32A7-10CE
struct RigSystem {
    /// Timer of the uptime.
    boot_shell_test::FakeEspClockApi timer;
    /// Uptime of the board.
    boot_shell_test::FakeTimeline uptime;
    /// RTOS ticks.
    FakeRtosTickApi ticks{kRigTickMs};
    /// Signals of the mailbox.
    FakeRadioSignals signals;
    /// Heartbeats.
    boot::HeartbeatMonitor monitor;
    /// Task creation.
    boot_shell_test::FakeEspTaskApi tasks;
    /// Stop condition.
    SetRun run;
};

/// Fakes of the settings the radio keeps.
// uses-cert: stamp GOLD DFB3-FD98-ACF5-BA8B
struct RigSettings {
    /// Settings of following.
    radio_test::FakeAfStore following;
    /// Antenna capacitors.
    radio_test::FakeAntennaStore antennas;
};

/// The records of the crystal.
// uses-cert: stamp GOLD B33E-0C93-1FC8-3111
struct RigRecords {
    /// Record of a calibration.
    radio_test::FakeXtalStore store;
    /// Legacy record of the EEPROM.
    radio_test::FakeLegacyXtal legacy;
};

/// What a test puts in place of the radio of the board.
// uses-cert: stamp GOLD 802C-9AEB-FF16-3E1D
struct RigRadio {
    /// The chip on the bus; the gated device of the board when null.
    platform::ISpiDevice* chip = nullptr;
    /// The ports of the trial image; none as in a release.
    radio_shell::RadioTrialPorts trial{};
};

/// Every seam of the radio, and the radio over them.
// uses-cert: stamp GOLD 7646-8951-BBDA-BC10
struct RadioStackRig {
    /// The radio of the board, without the trial image.
    RadioStackRig() = default;

    /// The radio over the chip and the trial ports the test chose.
    // uses-cert: stamp GOLD 73A5-57D9-6B30-8C79
    explicit RadioStackRig(const RigRadio& chosen) : radio(chosen) {}

    /// The board.
    RigBoard board;
    /// Time and tasks.
    RigSystem system;
    /// Records of the crystal.
    RigRecords records;
    /// Settings kept over a restart.
    RigSettings settings;
    /// What the user listens to.
    radio_test::FakeRadioUse use;
    /// The chip and the trial ports, as the test chose them.
    RigRadio radio;
    /// What the stack takes from the board.
    // uses-cert: stamp GOLD EE58-FA14-720E-46A2
    [[nodiscard]] radio_shell::RadioBoardSeams boardSeams()
    {
        platform::ISpiDevice& chip =
            radio.chip != nullptr ? *radio.chip : board.spi.device;
        return {board.analog,
                board.rstb,
                board.smode,
                board.intb,
                chip,
                {board.flash, board.u3},
                {{records.store, records.legacy},
                 settings.following,
                 settings.antennas}};
    }

    /// Time and tasks of the stack.
    // uses-cert: stamp GOLD DBBC-54C8-74B2-6A78
    [[nodiscard]] radio_shell::RadioSystemSeams systemSeams()
    {
        return {system.timer,   system.uptime, system.ticks, system.signals,
                system.monitor, {system.tasks, system.run}, use};
    }

    /// The unit under test.
    radio_shell::RadioStack stack{boardSeams(), systemSeams(), nullptr,
                                  radio.trial};

    /// Turns the analog side on, as its owner would after a command.
    // uses-cert: stamp GOLD 724B-2CAE-B329-B36B
    void powerOn()
    {
        board.analog.on = true;
        board.analog.cycles = board.analog.cycles.next();
    }
};

}  // namespace radio_shell_test
