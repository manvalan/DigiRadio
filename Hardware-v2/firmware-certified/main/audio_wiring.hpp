// uses-cert: stamp-file GOLD 50AD-C8DF-1253-305B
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
#include "dsp/chip_toslink_conditions.hpp"
#include "dsp/compressor_setup.hpp"
#include "dsp/core_probe.hpp"
#include "dsp/dsp_service.hpp"
#include "dsp/dsp_task_tick.hpp"
#include "dsp/eq_bank_switch.hpp"
#include "dsp/feature_applier.hpp"
#include "dsp/gated_adau_bus.hpp"
#include "dsp/gated_dsp_pins.hpp"
#include "dsp/gpio_dsp_pins.hpp"
#include "dsp/input_strip_writer.hpp"
#include "dsp/listening_desk.hpp"
#include "dsp/meter_demand.hpp"
#include "dsp/meter_sweeper.hpp"
#include "dsp/output_strip_writer.hpp"
#include "dsp/path_controls.hpp"
#include "dsp/program_image.hpp"
#include "dsp/program_loader.hpp"
#include "dsp/program_origin.hpp"
#include "dsp/ramped_speaker_level.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/scene_desk.hpp"
#include "dsp/speaker_correction_writer.hpp"
#include "dsp/snapshot_run_state.hpp"
#include "dsp/sound_controls.hpp"
#include "dsp/sound_restoring_setup.hpp"
#include "dsp/spi_adau_bus.hpp"
#include "dsp/strip_start_setup.hpp"
#include "dsp/toslink_enable_register.hpp"
#include "dsp/toslink_pin_register.hpp"
#include "dsp/toslink_power.hpp"
#include "dsp_ports/selectable_inputs.hpp"
#include "dsp_ports/sound_hold_adapter.hpp"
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
#include "dsp_ports/ota_update_activity.hpp"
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
#include "sound_v6_wiring.hpp"

namespace firmware {

struct SoundPortsV6;

struct Board;
struct Link;
struct ServicesParts;

/// SPI2 and its two chips. The host is set up again at every power-on of the
/// analog domain, before the first frame.
// uses-cert: stamp GOLD BABC-6AA3-4818-2291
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
// uses-cert: stamp GOLD 61B8-B378-F039-EEC1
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
// uses-cert: stamp GOLD 31F1-90E2-14C4-5C6D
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

/// What the writers of the outputs stand on. All must outlive them.
// uses-cert: stamp GOLD 4392-F972-261F-06CF
struct DspStripPorts {
    /// The chip.
    DspChip& chip;
    /// Its registers.
    dsp::AdauRegisters& registers;
    /// Safeload of the parameters.
    dsp::SafeloadWriter& safeload;
    /// Whether the core runs.
    const dsp::ICoreProbe& probe;
    /// The analog supply, only asked.
    const dsp::IAnalogPower& power;
    /// Whether a firmware update is being received.
    const boot::IOtaState& update;
};

/// The two registers of the optical transmitter, only for ToslinkPower.
// uses-cert: stamp GOLD 8135-5255-7A0B-6B90
struct DspToslinkRegisters {
    /// Both over the registers of the chip, which must outlive them.
    // uses-cert: stamp GOLD ECBB-0B63-A15B-4618
    explicit DspToslinkRegisters(dsp::AdauRegisters& registers) noexcept
        : enable(registers), pin(registers) {}

    /// SPDIF_TX_EN.
    dsp::mixer::ToslinkEnableRegister enable;
    /// TX_PWR, bit 2 of POWER_ENABLE1.
    dsp::mixer::ToslinkPinRegister pin;
};

/// The output strips and the power of the optical output.
// uses-cert: stamp GOLD 5695-B989-0706-8F4A
struct DspStripParts {
    /// Builds the writers over the chip.
    explicit DspStripParts(const DspStripPorts& ports) noexcept;

    /// Commands on the running program; the speaker volume is one of them.
    dsp::AudioControls controls;
    /// The volume of the speaker over the controls.
    dsp::RampedSpeakerLevel speaker;
    /// Writer of the output strips.
    dsp::mixer::OutputStripWriter outputs;
    /// The firmware update as the DSP asks about it.
    dsp_ports::OtaUpdateActivity updates;
    /// When the optical transmitter may be touched.
    dsp::ChipToslinkConditions conditions;
    /// SPDIF_TX_EN and TX_PWR, only for ToslinkPower.
    DspToslinkRegisters transmitter;
    /// The optical output.
    dsp::mixer::ToslinkPower toslink;
};

/// What the listener changes while the program runs.
// uses-cert: stamp GOLD DCA5-C446-A8A7-4944
struct DspMixParts {
    /// Builds the writers over the chip; all must outlive them.
    DspMixParts(DspChip& chip, dsp::SafeloadWriter& safeload,
                const dsp::ICoreProbe& probe,
                DspStripParts& strips);

    /// Writer of the input strips and of their headroom.
    dsp::mixer::InputStripWriter inputs;
    /// The equalizer: its two banks.
    dsp::mixer::EqBankSwitch banks;
    /// The wanted features over the equalizer.
    dsp::FeatureApplier features;
    /// The input heard, or the beep.
    dsp::ListeningDesk desk;
    /// Writer of the corrections of the outputs.
    dsp::mixer::SpeakerCorrectionWriter corrections;
    /// The inputs a scene may open.
    dsp_ports::SelectableInputs selectable{svc::kRoleSelectability};
    /// Mixer, equalizer and outputs.
    dsp::mixer::SceneDesk scenes;
};

/// What writes the sound of the running program.
// uses-cert: stamp GOLD C8FF-8832-EA04-CB75
struct DspSoundParts {
    /// Builds the writers over the slave port of the chip.
    DspSoundParts(DspChip& chip, dsp::AdauRegisters& registers,
                  const dsp::IAnalogPower& power,
                  const boot::IOtaState& update);

    /// Whether the core runs.
    dsp::CoreProbe probe;
    /// Safeload of the parameters.
    dsp::SafeloadWriter safeload;
    /// The output strips.
    DspStripParts strips;
    /// What the listener changes.
    DspMixParts mix;
    /// The compressor set after each download.
    dsp::CompressorSetup compressor;
    /// Compressor, then the features and levels, after each download.
    dsp::SoundRestoringSetup setup;
    /// The strips and then the setup: what completes a download.
    dsp::StripStartSetup start;
};

/// The parts the service of the chip stands on.
// uses-cert: stamp GOLD 6B57-85F3-586F-F021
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
// uses-cert: stamp GOLD 1C91-C680-3615-2DF5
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
    dsp::AudioControls& controls;
    /// Enhancement and dynamics.
    dsp::SoundControls sound;
    /// Paths and outputs.
    dsp::PathControls paths;
    /// Reads the meters while they are asked for.
    dsp::MeterSweeper meters;
};

/// The ports of the services over the mailbox of the DSP task.
// uses-cert: stamp GOLD 0DEF-4F4A-7BBB-098C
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

/// The gate of the DSP task and the reasons the services hold.
// uses-cert: stamp GOLD 8DEB-4EC3-3FAD-CB1A
struct SoundGate {
    /// The reasons in force, read by the DSP task.
    dsp::SoundHold hold;
    /// Held by the ordered switch-off.
    dsp_ports::SoundHoldAdapter stopping{hold, dsp::HoldReason::Stopping};
    /// Held by the fade of the sleep.
    dsp_ports::SoundHoldAdapter fading{hold, dsp::HoldReason::SleepFade};
    /// Held from the standby to the wake-up of the user.
    dsp_ports::SoundHoldAdapter standby{hold, dsp::HoldReason::Standby};
    /// Held before a restart or a rejection, and never lifted.
    dsp_ports::SoundHoldAdapter restarting{hold, dsp::HoldReason::Restart};
};

/// What the HTTP layer and the DSP task share about the meters.
// uses-cert: stamp GOLD 7F9D-41FA-4BAD-ADDA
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
/// out, and the ports over them. Built with the board, so
/// that the routes exist before the task; without the task a command waits
/// for its reply time and answers Timeout.
// uses-cert: stamp GOLD BE87-5BF9-B572-4419
struct DspExchange {
    /// Builds the ports over the mailbox and the snapshot; the clock must
    /// outlive them.
    explicit DspExchange(const dsp::IDspClock& clock) noexcept;

    /// Commands of the other tasks.
    dsp::AudioMailbox mailbox;
    /// The one gate of the sound and its holders.
    SoundGate gate;
    /// Status for the other tasks.
    dsp::AudioSnapshot snapshot;
    /// The sound section, over the same mailbox.
    dsp_ports::DspSound sound;
    /// Volume, mute and route of the services.
    DspSourcePorts sources;
    /// The meters.
    DspMeterSide meters;
};

/// The parts the task of the DSP stands on.
// uses-cert: stamp GOLD 4A3A-0F18-0CCC-0206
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
// uses-cert: stamp GOLD 3E1D-D9B8-AF45-3E3F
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
// uses-cert: stamp GOLD CD37-85A6-0193-3B21
struct DspStarted {
    /// The service, from the start on.
    std::optional<DspCore> core;
    /// The task, from the start on.
    std::optional<DspTask> task;
    /// Whether the downloaded program runs, for the other tasks.
    std::optional<dsp::SnapshotRunState> running;
};

/// What the DSP asks of the rest of the board; all outlive it.
// uses-cert: stamp GOLD 2371-929F-5910-A097
struct DspSideSources {
    /// The analog supply, only asked.
    const analog_views::AnalogGateView& analog;
    /// Time since boot.
    const core::IMonotonicClock& uptime;
    /// Whether a firmware update is being received.
    const boot::IOtaState& update;
};

/// The DSP: chip, program and sound built with the board; service and task
/// only once the program parsed.
// uses-cert: stamp GOLD A932-0450-777E-A7E4
struct DspSide {
    /// Builds the chip, the program and the sound writers.
    DspSide(platform::ISpiDevice& device, PlatformSide& side,
            const DspSideSources& sources);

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
// uses-cert: stamp GOLD 7699-14DF-DB1D-4377
struct RoutePorts {
    /// Builds them; commands nothing. All must outlive them.
    RoutePorts(RadioAccess& tuner, DspExchange& exchange,
               ServicesSide& services,
               const core::IMonotonicClock& clock) noexcept;

    /// The mixer over the DSP task and the chosen source.
    dsp_ports::MixerAdapter dspMixer;
    /// The audio port over the DSP task: sound, chosen source and volume.
    dsp_ports::AudioControlAdapter control;
    /// The ports that record what the listener asks.
    ListenerPorts listener;
    /// The v6 sound: its records and its ports.
    SoundV6Side mixing;
};

/// SPI2, the DSP, the Bluetooth output and the services of the radio, which
/// stand between the routes and the tuner and DSP ports.
// uses-cert: stamp GOLD EE8F-3EFB-77FB-B3C0
struct AudioSide {
    /// Builds everything over the board; reads, writes and starts nothing.
    /// The upkeep work runs before the works of the services in the loop.
    AudioSide(const ServicesParts& parts,
              const analog_views::AnalogGateView& analog,
              core::IPeriodic& upkeep, const boot::IOtaState& update);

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

/// What the routes of mixer, equalizer and outputs reach.
[[nodiscard]] SoundPortsV6 soundPortsOf(AudioSide& audio) noexcept;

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
