// uses-cert: stamp-file GOLD 8BB2-E45B-B64E-7F6F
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
// uses-cert: stamp GOLD C1C5-C2D8-53B7-6402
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
// uses-cert: stamp GOLD 78CC-E621-47C2-ECF4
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
// uses-cert: stamp GOLD 7DCF-0323-0B12-5689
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
// uses-cert: stamp GOLD 2FC1-9A75-5740-5991
DspProgram::DspProgram(DspChip& chip, const dsp::IAnalogPower& power)
    : registers(chip.bus),
      boot(registers, dsp::BootPorts{chip.pins, chip.delay, power}),
      loader(chip.bus, chip.delay),
      image(parsedProgram())
{
}

/// Every writer goes through the gated slave port.
// uses-cert: stamp GOLD 5F62-3A9C-9E68-EB1C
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
// uses-cert: stamp GOLD FE2F-408A-A7DA-911C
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
            controls)
{
}

/// The port reads and writes only through the mailbox and the snapshot.
// uses-cert: stamp GOLD FC0F-0E4F-B999-780F
DspExchange::DspExchange() noexcept
    : sound(mailbox, snapshot),
      control(mailbox, snapshot, sound),
      volume(mailbox),
      mute(mailbox),
      route(mailbox)
{
}

/// The task is pinned to the core of the DSP and fed to the heartbeat.
// uses-cert: stamp GOLD 28CF-4D1F-FC53-2F97
DspTask::DspTask(const DspTaskParts& parts)
    : tick(dsp::DspTaskPorts{
          parts.core.service, parts.core.controls, parts.exchange.mailbox,
          parts.exchange.snapshot,
          parts.clock,
          {parts.core.sound, parts.core.paths, parts.sound.features},
          {parts.core.origin, job}}),
      periodic(tick),
      tasks(dsp_shell::kDspTaskCore),
      task(tasks,
           boot_shell::PeriodicParts{periodic, parts.link.monitor,
                                     parts.link.clock, parts.link.delay,
                                     parts.run},
           dsp_shell::dspTaskPlan()),
      health(parts.exchange.snapshot, parts.power)
{
}

/// The DSP asks the analog supply from the view of the gate.
// uses-cert: stamp GOLD 8BAE-0AD7-C09A-2947
DspSide::DspSide(platform::ISpiDevice& device, PlatformSide& side,
                 const analog_views::AnalogGateView& analog,
                 const core::IMonotonicClock& uptime)
    : clock(uptime),
      chip(device, side, analog),
      program(chip, analog),
      sound(chip, program.registers)
{
}

/// The DSP device is the one of the shared host; the Bluetooth has its own
/// UART. The services sit on the ports of the DSP and on the tuner port that
/// startAudio attaches to the radio.
// uses-cert: stamp GOLD 3EE2-5C67-28A1-B6FB
AudioSide::AudioSide(const ServicesParts& parts,
                     const analog_views::AnalogGateView& analog,
                     core::IPeriodic& upkeep)
    : spi(analog),
      dsp(spi.dsp, parts.platform, analog, parts.link.clock),
      bt(parts.platform, parts.link.clock),
      services({parts.storage.nvs, analog, dsp.exchange.route,
                dsp.exchange.mute, dsp.exchange.volume, tuner.restore,
                parts.link.delay}),
      ports({tuner.routes, dsp.exchange.control, services, parts.link.clock}),
      loop(upkeep, services.jobs.list)
{
}

namespace {

/// Registers the check of the DSP; a refusal fails the peripheral summary.
// uses-cert: stamp GOLD EC88-FF2B-BBDE-D035
void registerDsp(Board& board, const diag::IDiagCheck& check)
{
    static_cast<void>(board.diagnostics.peripherals.add(
        diag::PeripheralCheck::Dsp, check));
}

/// Fails the DSP check with the reason, so that /api/diag tells it and the
/// image is never confirmed.
// uses-cert: stamp GOLD 1519-531E-2F7C-1300
void reportBadProgram(Board& board)
{
    Diagnostics& diagnostics = board.diagnostics;
    diagnostics.dspProgram.publish(diag::makeReading(
        diag::Outcome::Failed, kDspBadProgramDetail,
        board.base.platform.memory.clock.nowMs()));
    registerDsp(board, diagnostics.dspProgram);
}

}  // namespace

// uses-cert: stamp GOLD 8C01-DC42-F9C7-FA18
void startDsp(Board& board)
{
    Services& services = board.services;
    DspSide& dsp = services.audio.dsp;
    if (!dsp.program.image) {
        reportBadProgram(board);
        return;
    }
    const analog_views::AnalogGateView& analog =
        board.base.confirmation.analog;
    DspStarted& started = dsp.started;
    started.core.emplace(
        DspCoreParts{dsp.chip, dsp.program, dsp.sound, analog});
    started.task.emplace(DspTaskParts{*started.core, dsp.sound, dsp.exchange,
                                      dsp.clock, board.base.link,
                                      board.supervision.run, analog});
    registerDsp(board, started.task->health);
    static_cast<void>(started.task->task.start());
}

// uses-cert: stamp GOLD 902D-E660-22B8-0F21
void startAudio(Board& board)
{
    startRadio(board);
    AudioSide& audio = board.services.audio;
    RadioSide& radio = board.services.radio;
    audio.tuner.routes.attach(radio.tuner);
    audio.tuner.restore.attach(
        radio.stack->tuner(radio_shell::TunerCaller::Background));
    startDsp(board);
    startBluetooth(board);
    // A failed load leaves the defaults; the health part says which one.
    static_cast<void>(loadServices(audio.services));
    if (const auto& group = audio.services.sections.group) {
        board.web.members.services.bind(*group);
    }
}

}  // namespace firmware
