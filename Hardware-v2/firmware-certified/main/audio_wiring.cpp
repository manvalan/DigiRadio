// uses-cert: stamp-file GOLD 7CC4-B70A-3DA9-8AA6
/// @file
/// The audio side of the board: SPI2 shared by the tuner and the DSP, and
/// the DSP with its own task.
#include "audio_wiring.hpp"

#include <utility>

#include "dsp/adau_spi_device.hpp"
#include "dsp_ports/source_route_adapter.hpp"
#include "dsp_ports/stored_sound.hpp"
#include "dsp_shell/dsp_task_plan.hpp"
#include "dsp_shell/dsp_task_constants.hpp"
#include "dsp_shell/embedded_program.hpp"
#include "platform/spi_constants.hpp"
#include "radio_shell/radio_board_constants.hpp"

#include "radio_wiring.hpp"
#include "services_constants.hpp"
#include "wiring.hpp"

namespace firmware {

/// The tuner and the DSP are the two chips of the host.
// uses-cert: stamp GOLD 8ACB-E89D-CD47-4E1C
AudioSpi::AudioSpi(const platform::IPowerEpochSource& power) noexcept
    : host(platform::SpiHostId::Audio),
      bus({host, power},
          {platform::kSpiAudioPins,
           {radio_shell::kRadioSpiDevice, dsp::kAdauSpiDevice}}),
      tuner(bus, platform::SpiAudioChip::Tuner),
      dsp(bus, platform::SpiAudioChip::Dsp)
{
}

/// RESET and SELFBOOT are the objects of the analog bank, the ones the gate
/// floats.
// uses-cert: stamp GOLD 28C4-57D1-5158-54BE
DspChip::DspChip(platform::ISpiDevice& device, PlatformSide& side,
                 const dsp::IAnalogPower& power)
    : spiBus(device),
      bus(spiBus, power),
      gpioPins(side.analog.at<platform::kPinAdauReset.value()>(),
               side.analog.at<platform::kPinAdauSelfBoot.value()>()),
      pins(gpioPins, power),
      delay(rtos, busy)
{
}

namespace {

/// The embedded program, or nothing when it does not parse.
// uses-cert: stamp GOLD CD4F-0148-BBAB-AFF9
std::optional<dsp::ProgramImage> parsedProgram()
{
    auto parsed = dsp::ProgramImage::parse(dsp_shell::embeddedProgram());
    if (!parsed) {
        return std::nullopt;
    }
    return std::move(*parsed);
}

}  // namespace

/// The program is parsed once, at the build of the board.
// uses-cert: stamp GOLD 251A-5AC8-93A3-EB0F
DspProgram::DspProgram(DspChip& chip, const dsp::IAnalogPower& power)
    : registers(chip.bus),
      boot(registers, dsp::BootPorts{chip.pins, chip.delay, power}),
      loader(chip.bus, chip.delay),
      image(parsedProgram())
{
}

/// The desk and the equalizer write through the same safeload.
// uses-cert: stamp GOLD 7A28-518F-6A58-7C59
DspMixParts::DspMixParts(DspChip& chip, dsp::SafeloadWriter& safeload,
                         const dsp::ICoreProbe& probe, DspStripParts& strips)
    : inputs(safeload, chip.delay),
      banks({safeload, chip.bus, probe, chip.delay, inputs}),
      features(banks),
      desk({safeload, inputs, banks, probe}),
      corrections({safeload, chip.bus, strips.outputs}),
      scenes({desk, features, banks,
              {inputs, strips.outputs, strips.toslink}, corrections,
              selectable})
{
}

/// The speaker volume is the master volume of the program.
// uses-cert: stamp GOLD 3C72-9B92-D25E-998A
DspStripParts::DspStripParts(const DspStripPorts& ports) noexcept
    : controls(dsp::AudioPorts{ports.chip.bus, ports.chip.delay,
                               ports.probe}),
      speaker(controls),
      outputs({ports.safeload, ports.chip.delay, speaker}),
      updates(ports.update),
      conditions(ports.power, ports.probe, updates),
      transmitter(ports.registers),
      toslink({transmitter, conditions, outputs})
{
}

/// Every writer goes through the gated slave port.
// uses-cert: stamp GOLD 6F30-ED4A-20BB-0F09
DspSoundParts::DspSoundParts(DspChip& chip, dsp::AdauRegisters& registers,
                             const dsp::IAnalogPower& power,
                             const boot::IOtaState& update)
    : probe(registers),
      safeload(chip.bus, chip.delay),
      strips({chip, registers, safeload, probe, power, update}),
      mix(chip, safeload, probe, strips),
      compressor(chip.bus, chip.delay),
      setup(compressor, mix.features, mix.scenes),
      start(setup, strips.outputs, strips.toslink)
{
}

/// The image of the program part must hold a value.
// uses-cert: stamp GOLD A3F1-9C93-F93E-8A49
DspCore::DspCore(const DspCoreParts& parts) noexcept
    : service(dsp::DspServicePorts{parts.power, parts.program.boot,
                                   parts.program.loader,
                                   *parts.program.image, options,
                                   parts.program.registers,
                                   parts.chip.pins},
              parts.sound.probe, dsp::ProgramHooks{origin, parts.sound.start}),
      controls(parts.sound.strips.controls),
      sound(dsp::AudioPorts{parts.chip.bus, parts.chip.delay,
                            parts.sound.probe},
            controls),
      paths(dsp::AudioPorts{parts.chip.bus, parts.chip.delay,
                            parts.sound.probe},
            controls, parts.sound.mix.desk),
      meters(dsp::MeterSweeperPorts{parts.chip.bus, parts.chip.delay,
                                    parts.clock, parts.demand})
{
}

/// The port notes the demand it shares with the sweeper.
// uses-cert: stamp GOLD 9143-EF2B-3137-318A
DspMeterSide::DspMeterSide(const dsp::AudioSnapshot& snapshot,
                           const dsp::IDspClock& clock) noexcept
    : port(snapshot, demand, clock)
{
}

/// Each port only queues its command.
// uses-cert: stamp GOLD D06E-5D2A-8F4C-E19A
DspSourcePorts::DspSourcePorts(dsp::AudioMailbox& mailbox) noexcept
    : volume(mailbox), mute(mailbox), route(mailbox)
{
}

/// The ports read and write only through the mailbox and the snapshot.
// uses-cert: stamp GOLD F7B4-92CF-5162-C387
DspExchange::DspExchange(const dsp::IDspClock& clock) noexcept
    : sound(mailbox, snapshot),
      sources(mailbox),
      meters(snapshot, clock)
{
}

/// The task is pinned to the core of the DSP and fed to the heartbeat.
// uses-cert: stamp GOLD 0B9F-863D-56E8-8EC5
DspTask::DspTask(const DspTaskParts& parts)
    : tick(dsp::DspTaskPorts{
          parts.core.service, parts.core.controls, parts.exchange.mailbox,
          parts.exchange.snapshot,
          parts.clock,
          {parts.core.sound, parts.core.paths, parts.sound.mix.features,
           parts.sound.mix.scenes, &parts.sound.strips.toslink},
          {parts.core.origin, job, parts.exchange.gate.hold,
           parts.sound.strips.updates}},
          parts.core.meters),
      periodic(tick),
      tasks(dsp_shell::kDspTaskCore),
      task(tasks,
           boot_shell::PeriodicParts{periodic, parts.link.monitor,
                                     parts.link.clock, parts.link.delay,
                                     parts.run},
           dsp_shell::dspTaskPlan())
{
}

/// The DSP asks the analog supply from the view of the gate.
// uses-cert: stamp GOLD 44D4-58D0-FECE-C8A8
DspSide::DspSide(platform::ISpiDevice& device, PlatformSide& side,
                 const DspSideSources& sources)
    : clock(sources.uptime),
      chip(device, side, sources.analog),
      program(chip, sources.analog),
      sound(chip, program.registers, sources.analog, sources.update),
      exchange(clock),
      health(exchange.snapshot, sources.analog)
{
}

/// The mixer reads what the DSP task publishes and the services chose.
// uses-cert: stamp GOLD B421-CADD-A3B7-3B0E
RoutePorts::RoutePorts(RadioAccess& tuner, DspExchange& exchange,
                       ServicesSide& services,
                       const core::IMonotonicClock& clock) noexcept
    : dspMixer({exchange.mailbox, exchange.snapshot,
                services.listening.selector, services.library.playback}),
      control(exchange.mailbox, exchange.snapshot, exchange.sound,
              services.listening.selector),
      listener({tuner.routes, control, services, clock, dspMixer}),
      mixing({exchange.mailbox, exchange.snapshot}, listener.mixer,
             services.sound.records)
{
}

/// The DSP device is the one of the shared host; the Bluetooth has its own
/// UART. The services sit on the ports of the DSP and on the tuner port that
/// startAudio attaches to the radio.
// uses-cert: stamp GOLD E2B4-69C9-7E39-5339
AudioSide::AudioSide(const ServicesParts& parts,
                     const analog_views::AnalogGateView& analog,
                     core::IPeriodic& upkeep, const boot::IOtaState& update)
    : spi(analog),
      dsp(spi.dsp, parts.platform, {analog, parts.link.clock, update}),
      bt(parts.platform, parts.link.clock),
      services({parts.storage.nvs, analog, dsp.exchange.sources.route,
                dsp.exchange.sources.mute, dsp.exchange.sources.volume,
                tuner.restore, dsp.exchange.snapshot}),
      ports(tuner, dsp.exchange, services, parts.link.clock),
      loop(upkeep, services.jobs.list)
{
}

// uses-cert: stamp GOLD 4253-EBCA-568D-F307
SoundPortsV6 soundPortsOf(AudioSide& audio) noexcept
{
    SoundV6Side& side = audio.ports.mixing;
    return {side.mixer, side.equalizer, side.outputs,
            audio.dsp.exchange.meters.port};
}

// uses-cert: stamp GOLD 6733-ACEC-5030-3BE7
void registerDspCheck(Board& board)
{
    static_cast<void>(board.diagnostics.peripherals.add(
        diag::PeripheralCheck::Dsp, board.services.audio.dsp.health));
}

namespace {

/// Hands the stored sound to the DSP task, before it starts.
// uses-cert: stamp GOLD D839-D775-4871-DE51
void seedSound(AudioSide& audio, DspCore& core)
{
    ServicesSide& services = audio.services;
    services.sound.store.load();
    dsp_ports::SoundRecords& records = services.sound.records;
    const auto start = dsp_ports::startSound(
        {services.sound.store, records.scenes, records.presets,
         records.outputs,
         dsp_ports::dspSourceOf(
             services.library.playback.current().source())});
    audio.dsp.sound.mix.scenes.seed(start.sound);
    if (start.delay) {
        core.paths.seed(*start.delay);
    }
}

}  // namespace

// uses-cert: stamp GOLD 9BBA-01A6-417C-2BDD
void startDsp(Board& board)
{
    Services& services = board.services;
    DspSide& dsp = services.audio.dsp;
    if (!dsp.program.image) {
        dsp.health.reportBadProgram(dsp.clock.now());
        return;
    }
    const analog_views::AnalogGateView& analog =
        board.base.confirmation.analog;
    DspStarted& started = dsp.started;
    started.core.emplace(
        DspCoreParts{dsp.chip, dsp.program, dsp.sound, analog, dsp.clock,
                     dsp.exchange.meters.demand});
    started.task.emplace(
        DspTaskParts{*started.core, dsp.sound, dsp.exchange, dsp.clock,
                     board.base.link, board.supervision.run, analog});
    dsp.health.watch();
    started.running.emplace(dsp.exchange.snapshot, analog, dsp.clock,
                            started.core->origin);
    seedSound(board.services.audio, *started.core);
    static_cast<void>(started.task->task.start());
}

namespace {

/// The health shows the filesystem, the services and their late parts once
/// the start has built them.
// uses-cert: stamp GOLD A60E-AA75-402D-B060
void bindServicesHealth(Board& board)
{
    ServicesLoop& loop = board.services.loop;
    ServicesSections& sections = board.services.audio.services.sections;
    board.web.members.fs.bind(loop.fs, board.base.link.clock);
    sections.clock.bind(loop.time.clock.health);
    sections.sleep.bind(loop.time.sleep.health);
    if (const auto& group = sections.group) {
        board.web.members.bound.services.bind(*group);
    }
}

}  // namespace

// uses-cert: stamp GOLD 4E32-CF64-06BB-7C1B
void startAudio(Board& board)
{
    AudioSide& audio = board.services.audio;
    // Before the DSP task: a restart asked already holds the sound at once.
    board.base.persistence.boot.restartHold.attach(
        audio.dsp.exchange.gate.restarting);
    startRadio(board);
    RadioSide& radio = board.services.radio;
    audio.tuner.routes.attach(radio.late.tuner);
    audio.tuner.restore.attach(
        radio.stack->tuner(radio_shell::TunerCaller::Background));
    // Before the DSP, whose first sound follows the saved source. A failed
    // load leaves the defaults; the health part says which one.
    static_cast<void>(loadServices(audio.services));
    startDsp(board);
    // No scan for a saved network while the sound is held.
    board.supervision.wifi.work.saved.quiet.attach(
        audio.dsp.exchange.gate.hold);
    startBluetooth(board);
    bindServicesHealth(board);
}

}  // namespace firmware
