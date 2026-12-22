// uses-cert: stamp-file GOLD DC26-2B86-D9B1-3407
/// @file
/// A RadioStack over fakes of the board.
#pragma once

#include "../boot_shell/fake_timing_apis.hpp"
#include "../platform_core/command_key_for_tests.hpp"
#include "../platform_core/gate_rig.hpp"
#include "fake_radio_signals.hpp"
#include "fake_reopenable_spi.hpp"
#include "fake_rtos_tick_api.hpp"
#include "../radio_core/fake_xtal_stores.hpp"
#include "platform/board_constants.hpp"
#include "radio/boot_constants.hpp"
#include "radio/crystal_settings.hpp"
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
// uses-cert: stamp GOLD 73AC-8025-4CC8-A3DC
struct RigBoard {
    /// Enable line, switch and gate.
    platform_test::FakePowerDomain domain;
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

/// A board with no crystal record.
constexpr radio::ResolvedCrystal kFactoryCrystal{
    radio::kDefaultPowerUp, radio::CrystalOrigin::Default,
    radio::RecordState::Absent, radio::RecordState::Absent};

/// Every seam of the radio, and the radio over them.
// uses-cert: stamp GOLD 9293-1130-DFF1-9CB5
struct RadioStackRig {
    /// The board.
    RigBoard board;
    /// Time and tasks.
    RigSystem system;
    /// Crystal values of the boot.
    radio::CrystalSettings crystal{kFactoryCrystal};
    /// Record of a calibration.
    radio_test::FakeXtalStore store;
    /// The unit under test.
    radio_shell::RadioStack stack{
        {board.domain.gate, board.rstb, board.smode, board.intb, board.spi,
         board.flash, {crystal, store}},
        {system.timer, system.uptime, system.ticks, system.signals,
         system.monitor, system.tasks, system.run}};

    /// Powers the domain as a person would, and lets it settle.
    // uses-cert: stamp GOLD 8BB3-8E3E-FD0C-0201
    void powerOn()
    {
        const auto command = platform::CommandAuthority::fromCommand(
            platform_test::CommandKeyForTests::make(),
            platform::CommandSource::Http);
        static_cast<void>(board.domain.gate.enableAnalog(command, 0));
        system.uptime.setNowMs(platform::kAnalogSettleMs);
    }
};

}  // namespace radio_shell_test
