// uses-cert: stamp-file GOLD E98D-E815-84E6-528B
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
#include "radio/slide_health.hpp"
#include "radio/slide_health_box.hpp"
#include "radio/slide_health_feed.hpp"
#include "radio/slide_presenter.hpp"
#include "radio/slide_shelf.hpp"
#include "radio/unknown_dab_time.hpp"
#include "radio/smode_reset_pin.hpp"
#include "radio/stc_waiter.hpp"
#include "radio/store_images.hpp"
#include "radio/u3_store.hpp"
#include "radio/xtal_stores.hpp"
#include "radio_api/af_follow_adapter.hpp"
#include "radio_api/calibration_control_adapter.hpp"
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
// uses-cert: stamp GOLD A0F2-6D89-12EF-A9B8
struct RadioRecords {
    /// Records of the crystal.
    CrystalSeams crystal;
    /// Record of the settings of following.
    radio::IAfSettingsStore& following;
    /// Default antenna capacitor of each band.
    radio::IAntennaCapStore& antennas;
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
// uses-cert: stamp GOLD F138-880A-C219-7B4C
struct RadioScans {
    /// Published scan data.
    radio::ScanBox box;
};

/// Clock, pauses and sign of life of the radio, and its scan data.
// uses-cert: stamp GOLD 0150-413D-6E7A-1A33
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
// uses-cert: stamp GOLD 6604-4BEF-AFF0-20EA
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

/// The health of the slideshow: the box the other tasks read and what the
/// radio task publishes into it.
// uses-cert: stamp GOLD 2A6B-A3C8-3A27-7139
struct RadioSlideHealth {
    /// Over the counters of the collector, which must outlive it, and where
    /// the pictures are kept.
    RadioSlideHealth(const radio::SlideCounters& counters,
                     radio::SlideMemoryState memory);

    /// The health as last published, readable from any task.
    radio::SlideHealthBox box;
    /// What the task publishes into the box.
    radio::SlideHealthFeed feed;
};

/// The slideshow: what fills the shelf.
// uses-cert: stamp GOLD CD2A-0838-1FEB-5639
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
    /// The health of the slideshow and what publishes it.
    RadioSlideHealth health;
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
// uses-cert: stamp GOLD 635E-AB92-62FE-2929
struct RadioScanFront {
    /// Over the command queue and the scan data.
    RadioScanFront(RadioMailbox& mailbox, RadioPace& pace,
                   const radio::IAnalogState& analog);

    /// Scans run and awaited.
    radio_api::ScanCall call;
    /// Scan and spectrum ports.
    radio_api::RadioScanAdapter ports;
};

/// The ports that only read what the radio left.
// uses-cert: stamp GOLD C666-DC2E-7A7E-488E
struct RadioReaders {
    /// The reception and its score.
    radio_api::SignalMeterAdapter signal;
    /// The pictures of the slideshow.
    radio_api::SlideStoreAdapter slides;
    /// The health of the slideshow, as the radio task last published it.
    const radio::ISlideHealthSource& slideHealth;
};

/// The ports of the HTTP layer besides the scans.
// uses-cert: stamp GOLD BA61-C964-285F-59E8
struct RadioPorts {
    /// Tuner port.
    radio_api::TunerControlAdapter tuner;
    /// Calibration port.
    radio_api::CalibrationControlAdapter calibration;
    /// Service following port.
    radio_api::AfFollowAdapter follow;
    /// The ports that only read.
    RadioReaders readers;
    /// Tuner port of a task that must not be held by the radio.
    radio_api::TunerControlAdapter background;
};

/// What the front takes from the composition.
// uses-cert: stamp GOLD 8732-2398-8FA0-D8D0
struct FrontSeams {
    /// The board.
    const RadioBoardSeams& board;
    /// The system.
    const RadioSystemSeams& system;
    /// Shelf of the slideshow, none without one.
    radio::SlideShelf* slides;
};

/// What the other tasks reach the radio through, and its own loop.
// uses-cert: stamp GOLD CA6A-5BB6-1805-59A3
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
