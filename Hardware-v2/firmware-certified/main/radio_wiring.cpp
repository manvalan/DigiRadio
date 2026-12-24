// uses-cert: stamp-file GOLD E31D-E263-684B-A577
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
// uses-cert: stamp GOLD AA07-E4B9-C6E6-0131
RadioSeamParts::RadioSeamParts(boot_shell::IEspNvsApi& nvs,
                               storage::Eeprom24& eeprom,
                               const storage::IFileReader& files)
    : u3(files), stores(nvs, eeprom)
{
}

/// The radio reads the analog gate through the same view as the confirm,
/// and its images on U3 through the reader of the fs side, which runs the
/// first copy once the volume is mounted, before the services task starts.
// uses-cert: stamp GOLD 5125-89CE-2AAD-168E
RadioSide::RadioSide(const ServicesParts& parts,
                     const boot::IAnalogView& analog, FsSide& fs)
    : seams(parts.storage.nvs, parts.platform.memory.eeprom,
            fs.files.reader),
      analog(analog),
      diagnosis(parts.link.clock)
{
    fs.hook(seams.mirror);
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
// uses-cert: stamp GOLD 8F7B-2308-31C5-E537
api::ListenPorts listenPortsOf(const PlayPorts& ports,
                               const api::ICommandGate& gate) noexcept
{
    return api::ListenPorts{ports.listen, ports.stations.clock, gate};
}

}  // namespace

/// The routes reach the radio and the DSP only through their ports.
// uses-cert: stamp GOLD 5C11-2C83-9F1D-911F
PlayRoutes::PlayRoutes(const PlayPorts& ports,
                       const api::ICommandGate& gate) noexcept
    : tuner(ports.tuner, gate, listenPortsOf(ports, gate)),
      radio(ports, gate),
      profile(ports.audio, gate),
      stations(ports.stations, gate, listenPortsOf(ports, gate)),
      bluetooth(ports.bluetooth, gate),
      meters(ports.meters, gate)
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
// uses-cert: stamp GOLD FFFA-50EE-FBA5-FAFE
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
        .images = {seams.flash, seams.u3},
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

// uses-cert: stamp GOLD B16A-F5EC-1786-53C2
void startRadio(Board& board)
{
    RadioSide& radio = board.services.radio;
    radio.stack.emplace(radioBoardOf(board.services, board.base.platform),
                        radioSystemOf(board));
    static_cast<void>(radio.stack->start());
    radio.tuner.attach(radio.stack->tuner());
    radio.scan.attach(radio.stack->sweeps());
    board.web.members.radio.bind(radio.stack->health());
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
