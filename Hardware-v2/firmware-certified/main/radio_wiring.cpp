// uses-cert: stamp-file GOLD 3382-DB4B-9A9B-017F
/// @file
/// Composition of the radio: its seams, tuner and long routes, and start.
#include "radio_wiring.hpp"

namespace firmware {

/// The records read and write the production NVS and the EEPROM U1.
// uses-cert: stamp GOLD 93C8-25A8-360A-7563
RadioStores::RadioStores(boot_shell::IEspNvsApi& nvs,
                         storage::Eeprom24& eeprom)
    : crystal(nvs),
      legacy(eeprom),
      following(nvs),
      antennas(nvs),
      dabLine(nvs)
{
}

/// The copy reads the battery as an update does, and writes only through
/// the files of the fs side.
// uses-cert: stamp GOLD 8F21-B76B-53E3-32CC
RadioImageParts::RadioImageParts(const radio_shell::IFlashChipApi& flash,
                                 const RadioImageSources& sources)
    : internal(flash), mirror(internal, sources.power), u3(sources.files)
{
}

/// The IDF seams need nothing; the records need the NVS and the EEPROM.
// uses-cert: stamp GOLD FBA7-6114-AFEA-9E57
RadioSeamParts::RadioSeamParts(boot_shell::IEspNvsApi& nvs,
                               storage::Eeprom24& eeprom,
                               const RadioImageSources& sources)
    : images(flash, sources), stores(nvs, eeprom)
{
}

/// The radio reads the analog gate through the same view as the confirm,
/// and its images on U3 through the reader of the fs side, which runs the
/// first copy once the volume is mounted, before the services task starts.
// uses-cert: stamp GOLD 933D-430C-2A0C-7603
RadioSide::RadioSide(const ServicesParts& parts, const ServicesViews& views,
                     FsSide& fs)
    : seams(parts.storage.nvs, parts.platform.memory.eeprom,
            {fs.files.reader, views.power.updatePower}),
      analog(views.analog),
      diagnosis(parts.link.clock)
{
    fs.hook(seams.images.mirror);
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

/// The radio routes go through the command gate of the HTTP channel.
// uses-cert: stamp GOLD 4E99-78A4-B2E6-6401
RadioRoutes::RadioRoutes(const PlayPorts& ports,
                         const api::ICommandGate& gate) noexcept
    : seek(ports.tuner, gate),
      stationScan(ports.radio.scan, gate),
      bandScan(ports.radio.scan, gate),
      signal(ports.radio.signal, gate),
      curve(ports.radio.curve, {gate, ports.radio.update}),
      crystal(ports.radio.crystal, {gate, ports.radio.update})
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
// uses-cert: stamp GOLD 480B-E5B1-A1D4-2B3D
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
        .images = {seams.flash, seams.images.u3},
        .records = {{stores.crystal, stores.legacy},
                    stores.following,
                    stores.antennas,
                    stores.varactor,
                    stores.dabLine}};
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

// uses-cert: stamp GOLD 6AF0-EFCC-E5DA-9979
void startRadio(Board& board)
{
    RadioSide& radio = board.services.radio;
    radio.stack.emplace(radioBoardOf(board.services, board.base.platform),
                        radioSystemOf(board));
    static_cast<void>(radio.stack->start());
    radio.late.tuner.attach(radio.stack->tuner());
    radio.late.scan.attach(radio.stack->sweeps().ports);
    radio.late.signal.attach(radio.stack->readers().signal);
    radio.late.curve.attach(radio.stack->sweeps().curve);
    radio.late.crystal.attach(radio.stack->sweeps().crystal);
    radio.seams.images.health.bind(radio.stack->health());
    board.web.members.radio.bridge.bind(radio.seams.images.health);
    board.web.members.radio.extra.bindScan(radio.stack->scans());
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
