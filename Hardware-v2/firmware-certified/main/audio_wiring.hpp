// uses-cert: stamp-file GOLD B21C-3AA1-C842-8F96
/// @file
/// The audio side of the board: the single owner of SPI2, shared by the
/// tuner and the DSP, and the DSP with its own supervised task.
#pragma once

#include <optional>

#include "analog_views/analog_gate_view.hpp"
#include "composition/late_tuner_control.hpp"
#include "dsp/adau_boot.hpp"
#include "dsp/adau_registers.hpp"
#include "dsp/audio_controls.hpp"
#include "dsp/audio_mailbox.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp/compressor_setup.hpp"
#include "dsp/core_probe.hpp"
#include "dsp/dsp_service.hpp"
#include "dsp/dsp_task_tick.hpp"
#include "dsp/eq_writer.hpp"
#include "dsp/feature_applier.hpp"
#include "dsp/gated_adau_bus.hpp"
#include "dsp/gated_dsp_pins.hpp"
#include "dsp/gpio_dsp_pins.hpp"
#include "dsp/meter_demand.hpp"
#include "dsp/meter_sweeper.hpp"
#include "dsp/path_controls.hpp"
#include "dsp/program_image.hpp"
#include "dsp/program_loader.hpp"
#include "dsp/program_origin.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/snapshot_run_state.hpp"
#include "dsp/sound_controls.hpp"
#include "dsp/sound_restoring_setup.hpp"
#include "dsp/spi_adau_bus.hpp"
#include "dsp/verified_stage_writer.hpp"
#include "api/mixer_endpoint.hpp"
#include "dsp_ports/audio_control_adapter.hpp"
#include "dsp_ports/dsp_diag_check.hpp"
#include "dsp_ports/dsp_sound.hpp"
#include "dsp_ports/level_meters_adapter.hpp"
#include "dsp_ports/mixer_adapter.hpp"
#include "dsp_ports/mute_adapter.hpp"
#include "dsp_ports/source_route_adapter.hpp"
#include "dsp_ports/volume_adapter.hpp"
#include "dsp_shell/absent_board_options.hpp"
#include "dsp_shell/dsp_clock_adapter.hpp"
#include "dsp_shell/dsp_periodic.hpp"
#include "dsp_shell/idf_busy_wait_api.hpp"
#include "dsp_shell/idf_dsp_delay.hpp"
#include "dsp_shell/idle_dsp_job.hpp"
#include "dsp_shell/pinned_task_api.hpp"
#include "platform/shared_spi_bus.hpp"
#include "platform_shell/idf_spi_host_api.hpp"
#include "radio_shell/idf_rtos_tick_api.hpp"

#include "boot/periodic_compose.hpp"
#include "boot_shell/periodic_task.hpp"
#include "bt_wiring.hpp"
#include "platform_side.hpp"
#include "services_wiring.hpp"

namespace firmware {

struct Board;
struct Link;
struct ServicesParts;

/// SPI2 and its two chips. The host is set up again at every power-on of the
/// analog domain, before the first frame.
// uses-cert: stamp GOLD 4F63-65C9-413A-5BCC
struct AudioSpi {
    /// Touches no pin; the power epoch comes from the analog gate.
    explicit AudioSpi(const platform::IPowerEpochSource& power) noexcept;

    /// The IDF master driver of SPI2.
    platform_shell::IdfSpiHostApi host;
    /// The single owner of the host.
    platform::SharedSpiBus bus;
    /// The Si4684 on the shared host.
    platform::SharedSpiDevice tuner;
    /// The ADAU1452 on the shared host.
    platform::SharedSpiDevice dsp;
};

/// The slave port, the start lines and the waits of the ADAU1452. Bus and
/// lines answer only while the analog supply is usable.
// uses-cert: stamp GOLD AD85-E837-C401-E3E9
struct DspChip {
    /// Builds the chip over its SPI device and the pins of the analog bank.
    DspChip(platform::ISpiDevice& device, PlatformSide& side,
            const dsp::IAnalogPower& power);

    /// Frames of the slave port.
    dsp::SpiAdauBus spiBus;
    /// The slave port, refused while the supply is off.
    dsp::GatedAdauBus bus;
    /// Reset and SELFBOOT lines.
    dsp::GpioDspPins gpioPins;
    /// The lines, released while the supply is off.
    dsp::GatedDspPins pins;
    /// Ticks of the RTOS, for the long waits.
    radio_shell::IdfRtosTickApi rtos;
    /// Busy wait, for the short waits.
    dsp_shell::IdfBusyWaitApi busy;
    /// The waits between the steps.
    dsp_shell::IdfDspDelay delay;
};

/// The start of the chip and the program it runs.
// uses-cert: stamp GOLD F008-E168-4240-8691
struct DspProgram {
    /// Builds the start and parses the embedded program.
    DspProgram(DspChip& chip, const dsp::IAnalogPower& power);

    /// Registers of the chip.
    dsp::AdauRegisters registers;
    /// SPI-mode start of the chip.
    dsp::AdauBoot boot;
    /// Download of the program.
    dsp::ProgramLoader loader;
    /// The embedded program; empty when it does not parse.
    std::optional<dsp::ProgramImage> image;
};

/// What writes the sound of the running program.
// uses-cert: stamp GOLD 45D3-8C5B-D3EF-ABBE
struct DspSoundParts {
    /// Builds the writers over the slave port of the chip.
    DspSoundParts(DspChip& chip, const dsp::AdauRegisters& registers) noexcept;

    /// Whether the core runs.
    dsp::CoreProbe probe;
    /// Safeload of the parameters.
    dsp::SafeloadWriter safeload;
    /// Stages written and read back.
    dsp::VerifiedStageWriter stages;
    /// The equalizer.
    dsp::EqWriter eq;
    /// The wanted features over the equalizer.
    dsp::FeatureApplier features;
    /// The compressor set after each download.
    dsp::CompressorSetup compressor;
    /// Compressor, then the features, after each download.
    dsp::SoundRestoringSetup setup;
};

/// The parts the service of the chip stands on.
// uses-cert: stamp GOLD DC5A-658B-44A4-76AE
struct DspCoreParts {
    /// The chip.
    DspChip& chip;
    /// Its start and program, with a parsed image.
    DspProgram& program;
    /// The sound writers.
    DspSoundParts& sound;
    /// The analog supply, only asked.
    const dsp::IAnalogPower& power;
    /// Time of the DSP.
    const dsp::IDspClock& clock;
    /// Whether anyone looks at the meters.
    const dsp::MeterDemand& demand;
};

/// The service of the chip and the commands on its program.
// uses-cert: stamp GOLD 2B4B-FF46-228F-6205
struct DspCore {
    /// Builds the service; touches nothing until the first tick.
    explicit DspCore(const DspCoreParts& parts) noexcept;

    /// Whether the firmware's program is on the chip.
    dsp::ProgramOriginTracker origin;
    /// No stored options on this board: ESP32 I2S off.
    dsp_shell::AbsentBoardOptions options;
    /// One start for each power-on, then watch over the core.
    dsp::DspService service;
    /// Commands on the running program.
    dsp::AudioControls controls;
    /// Enhancement and dynamics.
    dsp::SoundControls sound;
    /// Paths and outputs.
    dsp::PathControls paths;
    /// Reads the meters while they are asked for.
    dsp::MeterSweeper meters;
};

/// The ports of the services over the mailbox of the DSP task.
// uses-cert: stamp GOLD 72B7-635C-A17D-ADAF
struct DspSourcePorts {
    /// Builds the ports; the mailbox must outlive them.
    explicit DspSourcePorts(dsp::AudioMailbox& mailbox) noexcept;

    /// Volume of the services.
    dsp_ports::VolumeAdapter volume;
    /// Source mute of the services.
    dsp_ports::MuteAdapter mute;
    /// Source route of the services.
    dsp_ports::SourceRouteAdapter route;
};

/// What the HTTP layer and the DSP task share about the meters.
// uses-cert: stamp GOLD 57D3-D0A3-5F63-BAF2
struct DspMeterSide {
    /// Builds the port; both must outlive it.
    DspMeterSide(const dsp::AudioSnapshot& snapshot,
                 const dsp::IDspClock& clock) noexcept;

    /// The last request for the meters.
    dsp::MeterDemand demand;
    /// The meter port of the HTTP layer.
    dsp_ports::LevelMetersAdapter port;
};

/// What the other tasks exchange with the DSP task: commands in, status
/// out, and the port of the HTTP layer over them. Built with the board, so
/// that the routes exist before the task; without the task a command waits
/// for its reply time and answers Timeout.
// uses-cert: stamp GOLD AF6B-FB93-403C-93C8
struct DspExchange {
    /// Builds the ports over the mailbox and the snapshot; the clock must
    /// outlive them.
    explicit DspExchange(const dsp::IDspClock& clock) noexcept;

    /// Commands of the other tasks.
    dsp::AudioMailbox mailbox;
    /// Status for the other tasks.
    dsp::AudioSnapshot snapshot;
    /// The sound section, over the same mailbox.
    dsp_ports::DspSound sound;
    /// The port of the HTTP layer: sound, source and volume.
    dsp_ports::AudioControlAdapter control;
    /// Volume, mute and route of the services.
    DspSourcePorts sources;
    /// The meters.
    DspMeterSide meters;
};

/// The parts the task of the DSP stands on.
// uses-cert: stamp GOLD 44D8-A16C-7A00-9687
struct DspTaskParts {
    /// The service and its commands.
    DspCore& core;
    /// The sound writers.
    DspSoundParts& sound;
    /// Mailbox and snapshot shared with the other tasks.
    DspExchange& exchange;
    /// Time of the DSP.
    const dsp_shell::DspClockAdapter& clock;
    /// Tasks, heartbeat and clock of the board.
    Link& link;
    /// Run condition of the loops.
    const boot::IRunCondition& run;
    /// The analog supply, only asked.
    const dsp::IAnalogPower& power;
};

/// The supervised task that owns the work on the chip.
// uses-cert: stamp GOLD 132A-C9AB-A8E7-D4B5
struct DspTask {
    /// Builds the tick and the task; starts nothing.
    explicit DspTask(const DspTaskParts& parts);

    /// No long work borrows the chip yet.
    dsp_shell::IdleDspJob job;
    /// One step of the service and the commands.
    dsp::DspTaskTick tick;
    /// The tick as a periodic work.
    dsp_shell::DspPeriodic periodic;
    /// Tasks pinned to the core of the DSP.
    dsp_shell::PinnedTaskApi tasks;
    /// The task.
    boot_shell::PeriodicTask task;
};

/// What exists only once the program parsed.
// uses-cert: stamp GOLD F129-8A4A-28A2-415E
struct DspStarted {
    /// The service, from the start on.
    std::optional<DspCore> core;
    /// The task, from the start on.
    std::optional<DspTask> task;
    /// Whether the downloaded program runs, for the other tasks.
    std::optional<dsp::SnapshotRunState> running;
};

/// The DSP: chip, program and sound built with the board; service and task
/// only once the program parsed.
// uses-cert: stamp GOLD B183-D4C6-1426-CC6E
struct DspSide {
    /// Builds the chip, the program and the sound writers.
    DspSide(platform::ISpiDevice& device, PlatformSide& side,
            const analog_views::AnalogGateView& analog,
            const core::IMonotonicClock& uptime);

    /// Time of the DSP, from the clock of the board.
    dsp_shell::DspClockAdapter clock;
    /// The chip.
    DspChip chip;
    /// Its start and program.
    DspProgram program;
    /// The sound writers.
    DspSoundParts sound;
    /// What the other tasks exchange with the DSP task.
    DspExchange exchange;
    /// The service and the task, from the start on.
    DspStarted started;
    /// The diag check: built with the board, so that it is registered
    /// before any task reads the registry.
    dsp_ports::DspDiagCheck health;
};

/// The ports of the routes over the DSP and the services.
// uses-cert: stamp GOLD 783A-46E6-9974-1242
struct RoutePorts {
    /// Builds them; commands nothing. All must outlive them.
    RoutePorts(RadioAccess& tuner, DspExchange& exchange,
               ServicesSide& services,
               const core::IMonotonicClock& clock) noexcept;

    /// The mixer over the DSP task and the chosen source.
    dsp_ports::MixerAdapter dspMixer;
    /// The ports that record what the listener asks.
    ListenerPorts listener;
};

/// SPI2, the DSP, the Bluetooth output and the services of the radio, which
/// stand between the routes and the tuner and DSP ports.
// uses-cert: stamp GOLD A337-1075-84F7-33C8
struct AudioSide {
    /// Builds everything over the board; reads, writes and starts nothing.
    /// The upkeep work runs before the works of the services in the loop.
    AudioSide(const ServicesParts& parts,
              const analog_views::AnalogGateView& analog,
              core::IPeriodic& upkeep);

    /// SPI2 and its chips.
    AudioSpi spi;
    /// The DSP.
    DspSide dsp;
    /// The Bluetooth output.
    BtSide bt;
    /// The radio as the services and the routes reach it; Unavailable until
    /// the start attaches it.
    RadioAccess tuner;
    /// Saved state, source selector, restore and their works.
    ServicesSide services;
    /// The tuner, audio and mixer ports the routes are given.
    RoutePorts ports;
    /// The upkeep, then the works of the services: what the loop owes this
    /// side.
    boot::PeriodicPair loop;
};

/// What the mixer route reaches: the recording mixer and the meters.
[[nodiscard]] api::MixerPorts mixerPortsOf(AudioSide& audio) noexcept;

/// Registers the diag check of the DSP; call it before any task reads the
/// registry. A refusal fails the peripheral summary.
void registerDspCheck(Board& board);

/// Builds the service and the task of the DSP, hands the diag check over to
/// the task and starts it. A program that did not parse leaves the DSP off
/// and its check Failed; the start goes on.
void startDsp(Board& board);

/// Starts the radio and the DSP, the two chips of SPI2, then the Bluetooth
/// output, and loads the saved state before the services loop starts.
void startAudio(Board& board);

}  // namespace firmware
