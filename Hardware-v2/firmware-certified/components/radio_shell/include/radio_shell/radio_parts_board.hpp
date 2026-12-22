// uses-cert: stamp-file GOLD C715-F202-FE51-4A1D
/// @file
/// The groups a RadioStack is made of.
#pragma once

#include "boot/clock.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "boot/run_condition.hpp"
#include "boot_shell/esp_clock_api.hpp"
#include "boot_shell/esp_task_api.hpp"
#include "platform/analog_gate.hpp"
#include "platform/gpio_pin.hpp"
#include "radio/analog_window.hpp"
#include "radio/beating_delay.hpp"
#include "radio/boot_loader.hpp"
#include "radio/crystal_settings.hpp"
#include "radio/cts_waiter.hpp"
#include "radio/gated_reset_pin.hpp"
#include "radio/gated_spi_device.hpp"
#include "radio/post_boot_configurator.hpp"
#include "radio/radio_parts.hpp"
#include "radio/radio_service.hpp"
#include "radio/service_list_box.hpp"
#include "radio/si_transport.hpp"
#include "radio/smode_reset_pin.hpp"
#include "radio/stc_waiter.hpp"
#include "radio/store_images.hpp"
#include "radio/xtal_stores.hpp"
#include "radio_api/calibration_control_adapter.hpp"
#include "radio_api/tuner_control_adapter.hpp"
#include "radio_shell/epoch_spi_device.hpp"
#include "radio_shell/flash_chip_api.hpp"
#include "radio_shell/heartbeat_alive.hpp"
#include "radio_shell/radio_clock.hpp"
#include "radio_shell/radio_delay.hpp"
#include "radio_shell/radio_mailbox.hpp"
#include "radio_shell/radio_signals.hpp"
#include "radio_shell/radio_task.hpp"
#include "radio_shell/rails_radio_analog.hpp"
#include "radio_shell/rtos_tick_api.hpp"
#include "radio_shell/store_flash_reader.hpp"

namespace radio_shell {

/// The crystal of the board. Both must outlive the stack.
// uses-cert: stamp GOLD 9FEF-B5E2-9CA4-113B
struct CrystalSeams {
    /// Values in use.
    radio::CrystalSettings& settings;
    /// Record of a calibration.
    radio::IXtalStore& store;
};

/// The lines of the chip and what gates them. All must outlive the stack.
// uses-cert: stamp GOLD 0AD8-DC14-9A13-D7B1
struct RadioBoardSeams {
    /// Analog gate, which also floats the lines below.
    const platform::AnalogGate& gate;
    /// RSTB, the same object the gate floats.
    platform::IGpioPin& rstb;
    /// SMODE, the same object the gate floats.
    platform::IGpioPin& smode;
    /// INTB, the same object the gate floats.
    const platform::IGpioPin& intb;
    /// SPI device of the chip.
    IReopenableSpi& spi;
    /// Main flash, which holds the image store.
    const IFlashChipApi& flash;
    /// Crystal values in use and their record.
    CrystalSeams crystal;
};

/// Time and tasks. All must outlive the stack.
// uses-cert: stamp GOLD 3AD2-672B-9D36-C429
struct RadioSystemSeams {
    /// Timer of the uptime, on 64 bits.
    const boot_shell::IEspClockApi& timer;
    /// Uptime of the board, the one the analog side was powered on.
    const boot::IClock& uptime;
    /// Ticks of the RTOS.
    IRtosTickApi& ticks;
    /// Signals of the mailbox.
    IRadioSignals& signals;
    /// Heartbeat monitor of the board.
    boot::HeartbeatMonitor& monitor;
    /// Creation of the task.
    boot_shell::IEspTaskApi& tasks;
    /// Stop condition of the task; the board's never stops it.
    const boot::IRunCondition& run;
};

/// RSTB and SPI behind the analog side.
// uses-cert: stamp GOLD CD0D-B920-664C-7C46
struct RadioLines {
    /// Gates the lines of the board.
    RadioLines(const RadioBoardSeams& board, const boot::IClock& uptime);

    /// Analog side.
    RailsRadioAnalog analog;
    /// Power-on in use.
    radio::AnalogWindow window;
    /// RSTB with SMODE.
    radio::SmodeResetPin modeReset;
    /// RSTB behind the window.
    radio::GatedResetPin rstb;
    /// SPI set up again after each power-on.
    EpochSpiDevice reopening;
    /// SPI behind the window.
    radio::GatedSpiDevice spi;
};

/// Clock, pauses and sign of life of the radio.
// uses-cert: stamp GOLD 83DA-550E-D1AE-77F3
struct RadioPace {
    /// Over the timer and the ticks.
    explicit RadioPace(const RadioSystemSeams& system);

    /// Uptime on 64 bits.
    RadioClock clock;
    /// Pause in ticks.
    RadioDelay delay;
    /// Heartbeat of the task.
    HeartbeatAlive alive;
    /// Pause that beats.
    radio::BeatingDelay beating;
};

/// The image store and the boot of the chip.
// uses-cert: stamp GOLD 0B1D-CFFF-D578-9E9F
struct RadioChip {
    /// Over the gated lines.
    RadioChip(const RadioBoardSeams& board, RadioLines& lines,
              RadioPace& pace);

    /// Image store.
    StoreFlashReader flash;
    /// Images of the store.
    radio::StoreImages images;
    /// Wait for CTS.
    radio::CtsWaiter cts;
    /// Commands.
    radio::SiTransport transport;
    /// Wait for the end of a tune.
    radio::StcWaiter stc;
    /// Configuration after BOOT.
    radio::PostBootConfigurator setup;
    /// Boot of the chip.
    radio::BootLoader loader;
};

/// What the other tasks reach the radio through, and its own loop.
// uses-cert: stamp GOLD 31D1-561D-8347-764A
struct RadioFront {
    /// Over the service.
    RadioFront(radio::RadioService& service, RadioPace& pace,
               IRadioSignals& signals);

    /// Published DAB services.
    radio::ServiceListBox lists;
    /// Command queue.
    RadioMailbox mailbox;
    /// Tuner port of the HTTP layer.
    radio_api::TunerControlAdapter tuner;
    /// Calibration port of the HTTP layer.
    radio_api::CalibrationControlAdapter calibration;
    /// Loop of the task.
    RadioTask task;
};

}  // namespace radio_shell
