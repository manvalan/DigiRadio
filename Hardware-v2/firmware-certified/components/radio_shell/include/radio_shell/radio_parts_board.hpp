// uses-cert: stamp-file GOLD D090-8B6A-8C53-372D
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
#include "platform/spi_device.hpp"
#include "radio/analog_state.hpp"
#include "radio/analog_window.hpp"
#include "radio/antenna_store.hpp"
#include "radio/beating_delay.hpp"
#include "radio/boot_loader.hpp"
#include "radio/chosen_images.hpp"
#include "radio/crystal_settings.hpp"
#include "radio/varactor_line.hpp"
#include "radio/cts_waiter.hpp"
#include "radio/af_control_box.hpp"
#include "radio/dab_following.hpp"
#include "radio/fm_following.hpp"
#include "radio/follow_controller.hpp"
#include "radio/fm_station_identity.hpp"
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
#include "radio/tune_stamp_box.hpp"
#include "radio/store_images.hpp"
#include "radio/u3_store.hpp"
#include "radio/xtal_stores.hpp"
#include "radio_api/af_follow_adapter.hpp"
#include "radio_api/antenna_curve_adapter.hpp"
#include "radio_api/calibration_control_adapter.hpp"
#include "radio_api/crystal_job_adapter.hpp"
#include "radio_api/crystal_job_proposal.hpp"
#include "radio_api/radio_scan_adapter.hpp"
#include "radio_api/signal_meter_adapter.hpp"
#include "radio_api/slide_store_adapter.hpp"
#include "radio_api/tuner_control_adapter.hpp"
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
// uses-cert: stamp GOLD 9AC9-B4E9-C186-856E
struct CrystalSeams {
    /// Record of a calibration.
    radio::IXtalStore& store;
    /// Legacy record of the EEPROM U1, read once when the stack is built.
    const radio::ILegacyXtalRecord& legacy;
};

/// The records kept across restarts. All must outlive the stack.
// uses-cert: stamp GOLD DDF4-108B-FED5-29B2
struct RadioRecords {
    /// Records of the crystal.
    CrystalSeams crystal;
    /// Record of the settings of following.
    radio::IAfSettingsStore& following;
    /// Default antenna capacitor of each band.
    radio::IAntennaCapStore& antennas;
    /// The DAB varactor line of every boot.
    const radio::IVaractorSource& varactor;
    /// The record of that line, which the curve of the antenna writes.
    radio::IVaractorStore& dabLine;
};

/// How the task of the radio is made and stopped. Both must outlive the
/// stack.
// uses-cert: stamp GOLD 9B2F-EC19-F28C-774A
struct RadioTasking {
    /// Creation of the task.
    boot_shell::IEspTaskApi& tasks;
    /// Stop condition of the task; the board's never stops it.
    const boot::IRunCondition& run;
};

/// Where the images of the chip are kept. Both must outlive the stack.
// uses-cert: stamp GOLD 1D8D-19A5-C7AE-4268
struct RadioImageSeams {
    /// Main flash, which holds the internal image store.
    const IFlashChipApi& flash;
    /// The image file on U3, the other copy of the images.
    const radio::IU3Store& u3;
};

/// What the stack takes from the board: the lines of the chip, the state of
/// the analog side that gates them, the image store and the records.
/// The stack creates none of them; all must outlive it.
// uses-cert: stamp GOLD BBF6-1BFA-DBC2-C4F8
struct RadioBoardSeams {
    /// Analog side: on only while the lines below may be used.
    const radio::IAnalogState& analog;
    /// RSTB, the same object the analog gate floats.
    platform::IGpioPin& rstb;
    /// SMODE, the same object the analog gate floats.
    platform::IGpioPin& smode;
    /// INTB, the same object the analog gate floats.
    const platform::IGpioPin& intb;
    /// SPI device of the chip; its bus is set up again by its owner after
    /// each power-on.
    platform::ISpiDevice& spi;
    /// The two copies of the images.
    RadioImageSeams images;
    /// Records of the crystal and of following.
    RadioRecords records;
};

/// Time and tasks. All must outlive the stack.
// uses-cert: stamp GOLD 8603-2AAA-B6FA-4EFA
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
    /// The task of the radio.
    RadioTasking tasking;
    /// Whether the radio is what the user listens to.
    const radio::IRadioUse& use;
};

/// RSTB and SPI behind the analog side.
// uses-cert: stamp GOLD 1746-19C3-338E-CC5F
struct RadioLines {
    /// Gates the lines of the board.
    explicit RadioLines(const RadioBoardSeams& board);

    /// Power-on in use.
    radio::AnalogWindow window;
    /// RSTB with SMODE.
    radio::SmodeResetPin modeReset;
    /// RSTB behind the window.
    radio::GatedResetPin rstb;
    /// SPI behind the window.
    radio::GatedSpiDevice spi;
};

/// What the scans publish.
// uses-cert: stamp GOLD 7907-88CF-BE85-8E51
struct RadioScans {
    /// Published scan data.
    radio::ScanBox box;
    /// What the crystal job found.
    radio::CrystalBox crystal{};
};

/// Clock, pauses and sign of life of the radio, its scan data and the
/// stamp of its last tune.
// uses-cert: stamp GOLD 7E9D-A88C-4138-05A4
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
    /// The last tune that worked, stamped with the clock.
    radio::TuneStampBox tunes;
};

/// The image store and the boot of the chip.
// uses-cert: stamp GOLD A1F0-61C5-378D-DF58
struct RadioChip {
    /// Over the gated lines.
    RadioChip(const RadioBoardSeams& board, RadioLines& lines,
              RadioPace& pace, const radio::CrystalSettings& crystal);

    /// Image store.
    StoreFlashReader flash;
    /// The copies of the images, chosen before every boot.
    radio::ChosenImages images;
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

/// Service following: its settings and its periodic job.
// uses-cert: stamp GOLD D280-C0C2-3E2D-CD82
struct RadioFollowing {
    /// Over the stored settings and the pauses of the radio.
    RadioFollowing(radio::IAfSettingsStore& store,
                   const radio::IRadioUse& use, RadioPace& pace);

    /// Settings and counters.
    radio::AfControlBox box;
    /// PI of the FM station.
    radio::FmStationReader station;
    /// Following on FM.
    radio::FmFollowing fm;
    /// Following on DAB.
    radio::DabFollowing dab;
    /// The job of the task.
    radio::FollowController controller;
};

/// The slideshow: what fills the shelf.
// uses-cert: stamp GOLD 4B43-46CD-FD7A-1B42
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
// uses-cert: stamp GOLD B796-EE3E-23CC-85B1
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
// uses-cert: stamp GOLD 3988-52B1-C15E-CDA9
struct RadioRds {
    /// The read over the published box.
    RadioRds();

    /// Published RDS.
    radio::RdsBox box;
    /// Read of the RDS FIFO.
    radio::RdsJob job;
};

/// The data of the programme on air and the jobs of the task.
// uses-cert: stamp GOLD BF6B-EE5D-343F-76C7
struct RadioProgramme {
    /// Over the shelf of the slideshow and the clock of the pauses;
    /// following must outlive it.
    RadioProgramme(radio::SlideShelf* shelf,
                   const core::IMonotonicClock& clock,
                   radio::IFollowingWork& follow);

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
// uses-cert: stamp GOLD 7ACA-08A0-4B88-1FF7
struct RadioScanFront {
    /// Over the command queue, the scan data, the board and the crystal
    /// values in use.
    RadioScanFront(RadioMailbox& mailbox, RadioPace& pace,
                   const RadioBoardSeams& board,
                   const radio::CrystalSettings& crystal);

    /// Scans run and awaited.
    radio_api::ScanCall call;
    /// Scan and spectrum ports.
    radio_api::RadioScanAdapter ports;
    /// Curve of the DAB antenna.
    radio_api::AntennaCurveAdapter curve;
    /// The check of the values a crystal job proposed.
    radio_api::CrystalJobProposal proposal;
    /// The crystal job.
    radio_api::CrystalJobAdapter crystal;
};

/// The ports that only read what the radio left.
// uses-cert: stamp GOLD 3BB3-7AC2-C968-A376
struct RadioReaders {
    /// The reception and its score.
    radio_api::SignalMeterAdapter signal;
    /// The pictures of the slideshow.
    radio_api::SlideStoreAdapter slides;
};

/// The ports of the HTTP layer besides the scans.
// uses-cert: stamp GOLD 6D1C-00BE-6FE7-05B0
struct RadioPorts {
    /// Tuner port of the routes: its tunes are those of a person.
    radio_api::TunerControlAdapter tuner;
    /// Calibration port.
    radio_api::CalibrationControlAdapter calibration;
    /// Service following port.
    radio_api::AfFollowAdapter follow;
    /// The ports that only read.
    RadioReaders readers;
    /// Tuner port of the resume, on a task that must not be held by the
    /// radio: its tunes are those of the resume.
    radio_api::TunerControlAdapter background;
};

/// What the front takes from the composition.
// uses-cert: stamp GOLD 9F6F-161B-030D-730D
struct FrontSeams {
    /// The board.
    const RadioBoardSeams& board;
    /// The system.
    const RadioSystemSeams& system;
    /// Shelf of the slideshow, none without one.
    radio::SlideShelf* slides;
    /// The crystal values in use.
    const radio::CrystalSettings& crystal;
};

/// What the other tasks reach the radio through, and its own loop.
// uses-cert: stamp GOLD 3B03-AAB1-D07C-1235
struct RadioFront {
    /// Over the service and the seams of the board.
    RadioFront(radio::RadioService& service, RadioPace& pace,
               const FrontSeams& seams);

    /// Published DAB services.
    radio::ServiceListBox lists;
    /// Command queue.
    RadioMailbox mailbox;
    /// Service following.
    RadioFollowing following;
    /// Programme on air.
    RadioProgramme programme;
    /// Scans of the HTTP layer.
    RadioScanFront scan;
    /// Tuner, calibration and following ports of the HTTP layer.
    RadioPorts ports;
    /// Loop of the task.
    RadioTask task;
};

}  // namespace radio_shell
