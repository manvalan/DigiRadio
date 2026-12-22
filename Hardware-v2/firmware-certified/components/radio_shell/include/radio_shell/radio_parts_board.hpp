// uses-cert: stamp-file GOLD A833-1E3A-2642-CB9F
/// @file
/// The groups a RadioStack is made of.
#pragma once

#include "core/monotonic_clock.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "boot/run_condition.hpp"
#include "boot_shell/esp_clock_api.hpp"
#include "boot_shell/esp_task_api.hpp"
#include "core/monotonic_clock.hpp"
#include "platform/gpio_pin.hpp"
#include "radio/analog_state.hpp"
#include "radio/analog_window.hpp"
#include "radio/beating_delay.hpp"
#include "radio/boot_loader.hpp"
#include "radio/crystal_settings.hpp"
#include "radio/cts_waiter.hpp"
#include "radio/gated_reset_pin.hpp"
#include "radio/gated_spi_device.hpp"
#include "radio/metadata_box.hpp"
#include "radio/post_boot_configurator.hpp"
#include "radio/programme_data.hpp"
#include "radio/radio_activities.hpp"
#include "radio/radio_parts.hpp"
#include "radio/radio_service.hpp"
#include "radio/rds_box.hpp"
#include "radio/rds_job.hpp"
#include "radio/service_data_job.hpp"
#include "radio/service_list_box.hpp"
#include "radio/si_transport.hpp"
#include "radio/smode_reset_pin.hpp"
#include "radio/stc_waiter.hpp"
#include "radio/store_images.hpp"
#include "radio/xtal_stores.hpp"
#include "radio_api/calibration_control_adapter.hpp"
#include "radio_api/radio_scan_adapter.hpp"
#include "radio_api/tuner_control_adapter.hpp"
#include "radio_shell/epoch_spi_device.hpp"
#include "radio_shell/flash_chip_api.hpp"
#include "radio_shell/heartbeat_alive.hpp"
#include "boot_shell/clock_adapter.hpp"
#include "radio_shell/radio_delay.hpp"
#include "radio_shell/radio_mailbox.hpp"
#include "radio_shell/radio_signals.hpp"
#include "radio_shell/radio_task.hpp"
#include "radio_shell/rtos_tick_api.hpp"
#include "radio_shell/store_flash_reader.hpp"

namespace radio_shell {

/// The records of the crystal. Both must outlive the stack.
// uses-cert: stamp GOLD 6E34-6294-7121-94ED
struct CrystalSeams {
    /// Record of a calibration.
    radio::IXtalStore& store;
    /// Legacy record of the EEPROM U1, read once when the stack is built.
    const radio::ILegacyXtalRecord& legacy;
};

/// What the stack takes from the board: the lines of the chip, the state of
/// the analog side that gates them, the image store and the crystal records.
/// The stack creates none of them; all must outlive it.
// uses-cert: stamp GOLD 3781-B6C7-7E88-422A
struct RadioBoardSeams {
    /// Analog side: on only while the lines below may be used.
    const radio::IAnalogState& analog;
    /// RSTB, the same object the analog gate floats.
    platform::IGpioPin& rstb;
    /// SMODE, the same object the analog gate floats.
    platform::IGpioPin& smode;
    /// INTB, the same object the analog gate floats.
    const platform::IGpioPin& intb;
    /// SPI device of the chip.
    IReopenableSpi& spi;
    /// Main flash, which holds the image store.
    const IFlashChipApi& flash;
    /// Records of the crystal.
    CrystalSeams crystal;
};

/// Time and tasks. All must outlive the stack.
// uses-cert: stamp GOLD 7E8E-995A-3948-1D5F
struct RadioSystemSeams {
    /// Timer of the uptime, on 64 bits.
    const boot_shell::IEspClockApi& timer;
    /// Uptime of the board, the one the analog side was powered on.
    const core::IMonotonicClock& uptime;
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
// uses-cert: stamp GOLD C1D1-69FC-6C2C-B2A3
struct RadioLines {
    /// Gates the lines of the board.
    explicit RadioLines(const RadioBoardSeams& board);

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

/// What the scans publish.
// uses-cert: stamp GOLD 7093-131E-7A57-344C
struct RadioScans {
    /// Published scan data.
    radio::ScanBox box;
};

/// Clock, pauses and sign of life of the radio, and its scan data.
// uses-cert: stamp GOLD 8D14-DFC6-0B5D-584A
struct RadioPace {
    /// Over the timer and the ticks.
    explicit RadioPace(const RadioSystemSeams& system);

    /// Uptime on 64 bits.
    boot_shell::ClockAdapter clock;
    /// Pause in ticks.
    RadioDelay delay;
    /// Heartbeat of the task.
    HeartbeatAlive alive;
    /// Pause that beats.
    radio::BeatingDelay beating;
    /// Scan data, stamped with the clock.
    RadioScans scans;
};

/// The image store and the boot of the chip.
// uses-cert: stamp GOLD 5F85-1908-AED3-3B89
struct RadioChip {
    /// Over the gated lines.
    RadioChip(const RadioBoardSeams& board, RadioLines& lines,
              RadioPace& pace, const radio::CrystalSettings& crystal);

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

/// The data of the programme on air and the jobs of the task.
// uses-cert: stamp GOLD 6FC5-80CE-9F7C-4993
struct RadioProgramme {
    /// Over the clock of the pauses.
    explicit RadioProgramme(const core::IMonotonicClock& clock);

    /// Raw bytes of a data block.
    radio::ServiceBlockBuffer buffer;
    /// Published programme.
    radio::MetadataBox box;
    /// Label of the service on air.
    radio::ProgrammeData data;
    /// Read of the data queue.
    radio::ServiceDataJob job;
    /// Published RDS.
    radio::RdsBox rdsBox;
    /// Read of the RDS FIFO.
    radio::RdsJob rdsJob;
    /// Jobs of the task besides the commands.
    radio::RadioActivities activities;
};

/// The scans as the HTTP layer reaches them.
// uses-cert: stamp GOLD B5E7-D8DF-C173-9CBF
struct RadioScanFront {
    /// Over the command queue and the scan data.
    RadioScanFront(RadioMailbox& mailbox, RadioPace& pace);

    /// Scans run and awaited.
    radio_api::ScanCall call;
    /// Scan and spectrum ports.
    radio_api::RadioScanAdapter ports;
};

/// What the other tasks reach the radio through, and its own loop.
// uses-cert: stamp GOLD 5DCE-2F0A-4513-A271
struct RadioFront {
    /// Over the service.
    RadioFront(radio::RadioService& service, RadioPace& pace,
               IRadioSignals& signals, const radio::IAnalogState& analog);

    /// Published DAB services.
    radio::ServiceListBox lists;
    /// Command queue.
    RadioMailbox mailbox;
    /// Programme on air.
    RadioProgramme programme;
    /// Scans of the HTTP layer.
    RadioScanFront scan;
    /// Tuner port of the HTTP layer.
    radio_api::TunerControlAdapter tuner;
    /// Calibration port of the HTTP layer.
    radio_api::CalibrationControlAdapter calibration;
    /// Loop of the task.
    RadioTask task;
};

}  // namespace radio_shell
