// uses-cert: stamp-file GOLD 1824-A1CF-04E4-CF76
/// @file
/// The audio side of the board: SPI2 shared by the tuner and the DSP, and
/// the DSP with its own task.
#include "audio_wiring.hpp"

#include <utility>

#include "dsp/adau_spi_device.hpp"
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

/// Every writer goes through the gated slave port.
// uses-cert: stamp GOLD 2E39-8ADE-1D90-2051
DspSoundParts::DspSoundParts(DspChip& chip,
                             const dsp::AdauRegisters& registers) noexcept
    : probe(registers),
      safeload(chip.bus, chip.delay),
      stages(safeload, chip.bus, probe),
      eq(stages),
      features(eq),
      compressor(chip.bus, chip.delay),
      setup(compressor, features)
{
}

/// The image of the program part must hold a value.
// uses-cert: stamp GOLD 3B29-CE15-5F45-6F8D
DspCore::DspCore(const DspCoreParts& parts) noexcept
    : service(dsp::DspServicePorts{parts.power, parts.program.boot,
                                   parts.program.loader,
                                   *parts.program.image, options,
                                   parts.program.registers,
                                   parts.chip.pins},
              parts.sound.probe, dsp::ProgramHooks{origin, parts.sound.setup}),
      controls(dsp::AudioPorts{parts.chip.bus, parts.chip.delay,
                               parts.sound.probe}),
      sound(dsp::AudioPorts{parts.chip.bus, parts.chip.delay,
                            parts.sound.probe},
            controls),
      paths(dsp::AudioPorts{parts.chip.bus, parts.chip.delay,
                            parts.sound.probe},
            controls),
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

/// The port reads and writes only through the mailbox and the snapshot.
// uses-cert: stamp GOLD 3905-79C1-B403-F391
DspExchange::DspExchange(const dsp::IDspClock& clock) noexcept
    : sound(mailbox, snapshot),
      control(mailbox, snapshot, sound),
      sources(mailbox),
      meters(snapshot, clock)
{
}

/// The task is pinned to the core of the DSP and fed to the heartbeat.
// uses-cert: stamp GOLD 7C89-3312-0CCD-69E7
DspTask::DspTask(const DspTaskParts& parts, const boot::IOtaState& ota)
    : update(ota),
      tick(dsp::DspTaskPorts{
          parts.core.service, parts.core.controls, parts.exchange.mailbox,
          parts.exchange.snapshot,
          parts.clock,
          {parts.core.sound, parts.core.paths, parts.sound.features},
          {parts.core.origin, job, parts.exchange.gate.hold, update}},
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
// uses-cert: stamp GOLD 55C4-F7D2-9E33-6B91
DspSide::DspSide(platform::ISpiDevice& device, PlatformSide& side,
                 const analog_views::AnalogGateView& analog,
                 const core::IMonotonicClock& uptime)
    : clock(uptime),
      chip(device, side, analog),
      program(chip, analog),
      sound(chip, program.registers),
      exchange(clock),
      health(exchange.snapshot, analog)
{
}

/// The mixer reads what the DSP task publishes and the services chose.
// uses-cert: stamp GOLD 01ED-7BE2-4DC5-7C1A
RoutePorts::RoutePorts(RadioAccess& tuner, DspExchange& exchange,
                       ServicesSide& services,
                       const core::IMonotonicClock& clock) noexcept
    : dspMixer({exchange.mailbox, exchange.snapshot,
                services.listening.selector, services.library.playback}),
      listener({tuner.routes, exchange.control, services, clock, dspMixer})
{
}

/// The DSP device is the one of the shared host; the Bluetooth has its own
/// UART. The services sit on the ports of the DSP and on the tuner port that
/// startAudio attaches to the radio.
// uses-cert: stamp GOLD 2FDF-73F7-FCC6-CF5D
AudioSide::AudioSide(const ServicesParts& parts,
                     const analog_views::AnalogGateView& analog,
                     core::IPeriodic& upkeep)
    : spi(analog),
      dsp(spi.dsp, parts.platform, analog, parts.link.clock),
      bt(parts.platform, parts.link.clock),
      services({parts.storage.nvs, analog, dsp.exchange.sources.route,
                dsp.exchange.sources.mute, dsp.exchange.sources.volume,
                tuner.restore, parts.link.delay}),
      ports(tuner, dsp.exchange, services, parts.link.clock),
      loop(upkeep, services.jobs.list)
{
}

// uses-cert: stamp GOLD 090F-866D-CD42-D3EA
api::MixerPorts mixerPortsOf(AudioSide& audio) noexcept
{
    return {audio.ports.listener.mixer, audio.dsp.exchange.meters.port};
}

// uses-cert: stamp GOLD 6733-ACEC-5030-3BE7
void registerDspCheck(Board& board)
{
    static_cast<void>(board.diagnostics.peripherals.add(
        diag::PeripheralCheck::Dsp, board.services.audio.dsp.health));
}

// uses-cert: stamp GOLD 1B19-DE3A-77BF-259C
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
                     board.base.link, board.supervision.run, analog},
        board.base.roaming.update);
    dsp.health.watch();
    started.running.emplace(dsp.exchange.snapshot, analog, dsp.clock,
                            started.core->origin);
    static_cast<void>(started.task->task.start());
}

// uses-cert: stamp GOLD 14CE-137C-7D8F-A9E4
void startAudio(Board& board)
{
    startRadio(board);
    AudioSide& audio = board.services.audio;
    RadioSide& radio = board.services.radio;
    audio.tuner.routes.attach(radio.tuner);
    audio.tuner.restore.attach(
        radio.stack->tuner(radio_shell::TunerCaller::Background));
    startDsp(board);
    // No scan for a saved network while the sound is held.
    board.supervision.wifiWork.saved.quiet.attach(audio.dsp.exchange.gate.hold);
    startBluetooth(board);
    // A failed load leaves the defaults; the health part says which one.
    static_cast<void>(loadServices(audio.services));
    board.web.members.fs.bind(board.services.loop.fs);
    if (const auto& group = audio.services.sections.group) {
        board.web.members.bound.services.bind(*group);
    }
}

}  // namespace firmware
