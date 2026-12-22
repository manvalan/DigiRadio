// uses-cert: stamp-file GOLD 1E4B-3103-A607-1FBF
/// @file
/// A RadioStack over fakes of the board.
#pragma once

#include "../boot_shell/fake_timing_apis.hpp"
#include "../platform_core/fake_gpio_pin.hpp"
#include "../radio_core/fake_antenna_store.hpp"
#include "fake_analog_state.hpp"
#include "fake_radio_signals.hpp"
#include "fake_reopenable_spi.hpp"
#include "fake_rtos_tick_api.hpp"
#include "../radio_core/fake_af_store.hpp"
#include "../radio_core/fake_radio_use.hpp"
#include "../radio_core/fake_xtal_stores.hpp"
#include "radio/boot_constants.hpp"
#include "radio_shell/radio_stack.hpp"
#include "radio_shell/radio_task_constants.hpp"
#include "store_chip_api.hpp"

namespace radio_shell_test {

/// A tick of one millisecond.
constexpr std::uint32_t kRigTickMs = 1;

/// Stop condition the test sets.
// uses-cert: stamp GOLD 78B5-9E73-F65E-2D6A
class SetRun final : public boot::IRunCondition {
public:
    /// What the test set.
    // uses-cert: stamp GOLD 68F8-9106-AAC5-64B6
    [[nodiscard]] bool keepRunning() const override { return running; }

    /// Whether the loop goes on.
    bool running = true;
};

/// Fakes of the lines of the chip and of the flash.
// uses-cert: stamp GOLD BC44-70EC-1C8D-78EE
struct RigBoard {
    /// Analog side, off until the test powers it.
    SetAnalog analog;
    /// RSTB.
    platform_test::FakeGpioPin rstb;
    /// SMODE.
    platform_test::FakeGpioPin smode;
    /// INTB.
    platform_test::FakeGpioPin intb;
    /// SPI bus.
    FakeReopenableSpi spi;
    /// Flash with the image store.
    StoreChipApi flash;
};

/// Fakes of time and tasks.
// uses-cert: stamp GOLD 217C-C29C-C5AD-AEF9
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
// uses-cert: stamp GOLD B4A9-18DD-64BB-6E4E
struct RigSettings {
    /// Settings of following.
    radio_test::FakeAfStore following;
    /// Antenna capacitors.
    radio_test::FakeAntennaStore antennas;
};

/// Every seam of the radio, and the radio over them.
// uses-cert: stamp GOLD ED78-FC8E-644E-52B6
struct RadioStackRig {
    /// The board.
    RigBoard board;
    /// Time and tasks.
    RigSystem system;
    /// Record of a calibration.
    radio_test::FakeXtalStore store;
    /// Legacy record of the EEPROM.
    radio_test::FakeLegacyXtal legacy;
    /// Settings kept over a restart.
    RigSettings settings;
    /// What the user listens to.
    radio_test::FakeRadioUse use;
    /// What the stack takes from the board.
    // uses-cert: stamp GOLD 672A-9E2B-6923-90A2
    [[nodiscard]] radio_shell::RadioBoardSeams boardSeams()
    {
        return {board.analog,
                board.rstb,
                board.smode,
                board.intb,
                board.spi,
                board.flash,
                {{store, legacy}, settings.following, settings.antennas}};
    }

    /// Time and tasks of the stack.
    // uses-cert: stamp GOLD 6649-48BF-78C6-6ACF
    [[nodiscard]] radio_shell::RadioSystemSeams systemSeams()
    {
        return {system.timer,   system.uptime, system.ticks, system.signals,
                system.monitor, {system.tasks, system.run}, use};
    }

    /// The unit under test.
    radio_shell::RadioStack stack{boardSeams(), systemSeams()};

    /// Turns the analog side on, as its owner would after a command.
    // uses-cert: stamp GOLD DB0B-AF17-6976-9866
    void powerOn()
    {
        board.analog.on = true;
        board.analog.cycles = board.analog.cycles.next();
    }
};

}  // namespace radio_shell_test
