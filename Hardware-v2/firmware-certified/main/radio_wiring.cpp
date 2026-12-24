// uses-cert: stamp-file GOLD 316B-2E62-FE27-C1C2
/// @file
/// Composition of the radio: its seams, tuner and long routes, and start.
#include "radio_wiring.hpp"

namespace firmware {

/// The records read and write the production NVS and the EEPROM U1.
// uses-cert: stamp GOLD 6FB2-45AE-5BDD-2883
RadioStores::RadioStores(boot_shell::IEspNvsApi& nvs,
                         storage::Eeprom24& eeprom)
    : crystal(nvs), legacy(eeprom), following(nvs), antennas(nvs)
{
}

/// The IDF seams need nothing; the records need the NVS and the EEPROM.
// uses-cert: stamp GOLD 9FEF-E2B7-0E43-E656
RadioSeamParts::RadioSeamParts(boot_shell::IEspNvsApi& nvs,
                               storage::Eeprom24& eeprom)
    : stores(nvs, eeprom)
{
}

/// The radio reads the analog gate through the same view as the confirm.
// uses-cert: stamp GOLD D9CC-F50B-CD2C-CCA4
RadioSide::RadioSide(const ServicesParts& parts,
                     const boot::IAnalogView& analog)
    : seams(parts.storage.nvs, parts.platform.memory.eeprom),
      analog(analog),
      diagnosis(parts.link.clock)
{
}

/// Every tuner route goes through the command gate of the HTTP channel.
// uses-cert: stamp GOLD 8BEC-F848-233A-665C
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
// uses-cert: stamp GOLD 1428-6369-AD9A-AA4F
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
// uses-cert: stamp GOLD 412B-B505-D630-EBEA
api::ListenPorts listenPortsOf(const PlayPorts& ports,
                               const api::ICommandGate& gate) noexcept
{
    return api::ListenPorts{ports.listen.start, ports.stations.clock, gate};
}

}  // namespace

/// The routes reach the radio and the DSP only through their ports.
// uses-cert: stamp GOLD F768-E5DF-0765-1913
PlayRoutes::PlayRoutes(const PlayPorts& ports,
                       const api::ICommandGate& gate) noexcept
    : tuner(ports.tuner, gate, listenPortsOf(ports, gate)),
      radio(ports, gate),
      profile(ports.audio, gate),
      stations(ports.stations, gate, listenPortsOf(ports, gate)),
      bluetooth(ports.bluetooth, gate),
      meters(ports.meters, gate),
      sleep(ports.listen.sleep, gate)
{
}

/// Both read the same port.
// uses-cert: stamp GOLD DF35-36C2-A8AA-C1B9
MeterRoutes::MeterRoutes(const api::ILevelMeters& port,
                         const api::ICommandGate& gate) noexcept
    : levels(port, gate), vu(port, gate)
{
}

namespace {

/// The lines, the SPI, the flash and the records of the radio. RSTB, SMODE
/// and INTB are the objects of the analog bank, the ones the gate floats.
// uses-cert: stamp GOLD AE47-B5B2-B2DC-E802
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
// uses-cert: stamp GOLD B836-A3AD-2565-746B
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

// uses-cert: stamp GOLD 653B-DB81-250D-0509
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

// uses-cert: stamp GOLD C1F0-3E00-B50F-A499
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
