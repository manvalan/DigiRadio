// uses-cert: stamp-file GOLD C879-1B65-2120-A35D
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
#include "radio/slide_collector.hpp"
#include "radio/slide_presenter.hpp"
#include "radio/slide_shelf.hpp"
#include "radio/unknown_dab_time.hpp"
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

/// The slideshow: what fills the shelf.
// uses-cert: stamp GOLD 7FCA-FE49-64DA-D93C
struct RadioSlides {
    /// Over the shelf of the composition, which may be none, and the clock
    /// of the pauses.
    RadioSlides(radio::SlideShelf* outer, const core::IMonotonicClock& clock);

    /// Stands in without a shelf: no buffer, so no slideshow.
    radio::SlideShelf none{radio::SlideMemory{}};
    /// Where the pictures go.
    radio::SlideShelf& shelf;
    /// The DAB time, which nothing reads yet.
    radio::UnknownDabTime time;
    /// TriggerTime of the pictures.
    radio::SlidePresenter presenter;
    /// What the data became.
    radio::SlideCounters counters{};
    /// Assembly of the data groups.
    radio::SlideCollector collector;
};

/// The data of the DAB service on air.
// uses-cert: stamp GOLD 22C1-C475-2A35-391F
struct RadioLabel {
    /// Over the intake of the slideshow.
    explicit RadioLabel(radio::SlideIntake& slides);

    /// Raw bytes of a data block.
    radio::ServiceBlockBuffer buffer;
    /// Published programme.
    radio::MetadataBox box;
    /// Label of the service on air.
    radio::ProgrammeData data;
    /// Read of the data queue.
    radio::ServiceDataJob job;
};

/// The data of the FM station.
// uses-cert: stamp GOLD CD62-2BB3-D439-43AF
struct RadioRds {
    /// The read over the published box.
    RadioRds();

    /// Published RDS.
    radio::RdsBox box;
    /// Read of the RDS FIFO.
    radio::RdsJob job;
};

/// The data of the programme on air and the jobs of the task.
// uses-cert: stamp GOLD 41A0-943A-481B-67D2
struct RadioProgramme {
    /// Over the shelf of the slideshow and the clock of the pauses.
    RadioProgramme(radio::SlideShelf* shelf,
                   const core::IMonotonicClock& clock);

    /// Slideshow.
    RadioSlides slides;
    /// DAB data.
    RadioLabel dab;
    /// FM data.
    RadioRds fm;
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

/// What the front takes from the composition.
// uses-cert: stamp GOLD FEBC-90BA-525B-2E6B
struct FrontSeams {
    /// State of the analog side.
    const radio::IAnalogState& analog;
    /// Shelf of the slideshow, none without one.
    radio::SlideShelf* slides;
};

/// What the other tasks reach the radio through, and its own loop.
// uses-cert: stamp GOLD 60D3-7114-E55B-4137
struct RadioFront {
    /// Over the service and the seams of the board.
    RadioFront(radio::RadioService& service, RadioPace& pace,
               IRadioSignals& signals, const FrontSeams& seams);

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
