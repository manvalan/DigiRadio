// uses-cert: stamp-file GOLD 3728-55A5-91B9-D074
/// @file
/// Composition of the radio: its seams, tuner and long routes, and start.
#include "radio_wiring.hpp"

namespace firmware {

/// The records read and write the production NVS and the EEPROM U1.
// uses-cert: stamp GOLD 9983-AD1C-E0D5-511A
RadioStores::RadioStores(boot_shell::IEspNvsApi& nvs,
                         storage::Eeprom24& eeprom)
    : crystal(nvs), legacy(eeprom), following(nvs), antennas(nvs)
{
}

/// The IDF seams need nothing; the records need the NVS and the EEPROM.
// uses-cert: stamp GOLD 37B0-1454-4768-F74B
RadioSeamParts::RadioSeamParts(boot_shell::IEspNvsApi& nvs,
                               storage::Eeprom24& eeprom)
    : stores(nvs, eeprom)
{
}

/// The radio reads the analog gate through the same view as the confirm.
// uses-cert: stamp GOLD 50CD-7110-C383-67DA
RadioSide::RadioSide(const ServicesParts& parts,
                     const boot::IAnalogView& analog)
    : seams(parts.storage.nvs, parts.platform.memory.eeprom),
      analog(analog),
      diagnosis(parts.link.clock)
{
}

/// Every tuner route goes through the command gate of the HTTP channel.
// uses-cert: stamp GOLD 2605-4934-9DA4-0084
TunerRoutes::TunerRoutes(api::ITunerControl& tuner,
                         const api::ICommandGate& gate,
                         const api::ListenPorts& listen) noexcept
    : status(tuner, gate),
      services(tuner, gate),
      tune(tuner, gate, listen),
      play(tuner, gate, listen)
{
}

/// The long radio routes go through the command gate of the HTTP channel.
// uses-cert: stamp GOLD 25A3-B638-36FB-C7AC
RadioLongRoutes::RadioLongRoutes(const PlayPorts& ports,
                                 const api::ICommandGate& gate) noexcept
    : seek(ports.tuner, gate),
      stationScan(ports.scan, gate),
      bandScan(ports.scan, gate)
{
}

namespace {

/// The start of listening, dated by the clock of the station recall and
/// gated as the other routes are.
// uses-cert: stamp GOLD 708C-DC27-A8BD-31E0
api::ListenPorts listenPortsOf(const PlayPorts& ports,
                               const api::ICommandGate& gate) noexcept
{
    return api::ListenPorts{ports.listen.start, ports.stations.clock, gate};
}

}  // namespace

/// The routes reach the radio and the DSP only through their ports.
// uses-cert: stamp GOLD A0EF-93DA-16F1-DF2E
PlayRoutes::PlayRoutes(const PlayPorts& ports,
                       const api::ICommandGate& gate) noexcept
    : tuner(ports.tuner, gate, listenPortsOf(ports, gate)),
      radio(ports, gate),
      profile(ports.audio, gate),
      stations(ports.stations, gate, listenPortsOf(ports, gate)),
      bluetooth(ports.bluetooth, gate),
      sound(ports.sound, gate),
      sleep(ports.listen.sleep, gate)
{
}

/// The mixer route reads the same meters as the two reads.
// uses-cert: stamp GOLD 3759-9AC3-0ED0-97C4
SoundRoutes::SoundRoutes(const SoundPortsV6& ports,
                         const api::ICommandGate& gate) noexcept
    : meters(ports.meters, gate),
      mixer({ports.mixer, ports.meters}, gate),
      scenes(ports.mixer, gate),
      equalizer(ports.equalizer, gate),
      speaker(ports.outputs, dsp::MixerOutput::BtSpeaker, gate),
      toslink(ports.outputs, dsp::MixerOutput::Toslink, gate),
      esp32(ports.outputs, dsp::MixerOutput::Esp32, gate)
{
}

/// Both read the same port.
// uses-cert: stamp GOLD 4902-1E25-EE6F-A03D
MeterRoutes::MeterRoutes(const api::ILevelMeters& port,
                         const api::ICommandGate& gate) noexcept
    : levels(port, gate), vu(port, gate)
{
}

namespace {

/// The lines, the SPI, the flash and the records of the radio. RSTB, SMODE
/// and INTB are the objects of the analog bank, the ones the gate floats.
// uses-cert: stamp GOLD 24F3-BE4F-546C-9288
radio_shell::RadioBoardSeams radioBoardOf(Services& services,
                                          PlatformSide& side)
{
    RadioSide& radio = services.radio;
    auto& pins = side.analog;
    RadioSeamParts& seams = radio.seams;
    RadioStores& stores = seams.stores;
    return radio_shell::RadioBoardSeams{
        .analog = radio.analog,
        .rstb = pins.at<platform::kPinSi4684Rstb.value()>(),
        .smode = pins.at<platform::kPinSi4684Smode.value()>(),
        .intb = pins.at<platform::kPinSi4684Intb.value()>(),
        .spi = services.audio.spi.tuner,
        .flash = seams.flash,
        .records = {{stores.crystal, stores.legacy},
                    stores.following,
                    stores.antennas}};
}

/// Time, tasks and heartbeat of the radio: the ones of the board.
// uses-cert: stamp GOLD 206D-92F9-D29C-AE33
radio_shell::RadioSystemSeams radioSystemOf(Board& board)
{
    RadioSide& radio = board.services.radio;
    Link& link = board.base.link;
    return radio_shell::RadioSystemSeams{
        .timer = board.seams.time.clock,
        .uptime = link.clock,
        .ticks = radio.seams.ticks,
        .signals = radio.seams.signals,
        .monitor = link.monitor,
        .tasking = {link.tasks, board.supervision.run},
        .use = radio.use};
}

}  // namespace

// uses-cert: stamp GOLD 060F-2FA6-FBDF-EF1F
void startRadio(Board& board)
{
    RadioSide& radio = board.services.radio;
    radio.stack.emplace(radioBoardOf(board.services, board.base.platform),
                        radioSystemOf(board));
    static_cast<void>(radio.stack->start());
    radio.tuner.attach(radio.stack->tuner());
    radio.scan.attach(radio.stack->sweeps());
    board.web.members.radio.bridge.bind(radio.stack->health());
    radio.diagnosis.health.bind(radio.stack->health());
}

// uses-cert: stamp GOLD C8C0-271D-F53E-142D
void registerRadioChecks(Board& board)
{
    composition::PeripheralDiagnostics& registry =
        board.diagnostics.peripherals;
    const diag::RadioChecks& checks = board.services.radio.diagnosis;
    static_cast<void>(
        registry.add(diag::PeripheralCheck::Radio, checks.radio));
    static_cast<void>(
        registry.add(diag::PeripheralCheck::Si4684Store, checks.store));
}

}  // namespace firmware
