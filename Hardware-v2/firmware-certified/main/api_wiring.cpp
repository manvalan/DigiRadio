// uses-cert: stamp-file GOLD 57A0-5863-9A1B-0536
/// @file
/// Composition of the application API: its routes, the stand-ins of the
/// parts not composed yet and the worker of the long routes.
#include "wiring.hpp"

namespace firmware {
namespace {

/// The four tuner routes over the radio; the extended radio routes are not
/// composed in this image.
// uses-cert: stamp GOLD 3E1B-EA54-D4CF-BB5D
net_shell::TunerApiEndpoints tunerRoutesOf(ApiSide& api)
{
    boot::IEndpoint& none = api.notComposed.plain;
    return net_shell::TunerApiEndpoints{
        .status = api.play.tuner.status,
        .services = api.play.tuner.services,
        .tune = api.play.tuner.tune,
        .play = api.play.tuner.play,
        .radio = {.follow = none,
                  .signal = none,
                  .spectrum = none,
                  .slide = {api.notComposed.slide, api.gate},
                  .antenna = none}};
}

/// The DSP routes: the reads of the meters; the others are not composed in
/// this image.
// uses-cert: stamp GOLD 7D19-3562-E5A7-2B5D
net_shell::DspApiEndpoints dspRoutesOf(ApiSide& api)
{
    boot::IEndpoint& none = api.notComposed.plain;
    return net_shell::DspApiEndpoints{.levels = api.play.meters.levels,
                                      .vu = api.play.meters.vu,
                                      .params = none,
                                      .features = none,
                                      .bridgeOn = none,
                                      .bridgeOff = none,
                                      .eeprom = none};
}

/// The short Bluetooth routes, over the speaker side.
// uses-cert: stamp GOLD 5347-7F65-2AFB-B5CE
net_shell::BluetoothApiEndpoints bluetoothRoutesOf(BtApiRoutes& bt)
{
    return net_shell::BluetoothApiEndpoints{
        .status = bt.queries.status,
        .paired = bt.queries.paired,
        .codec = bt.queries.codec,
        .speaker = bt.queries.speaker,
        .commands = {.pair = bt.commands.pair,
                     .pairStop = bt.commands.pairStop,
                     .disconnect = bt.commands.disconnect,
                     .autoReconnect = bt.commands.autoReconnect}};
}

/// The audio profile, the mixer and the meters over the DSP, and the
/// Bluetooth output; the other sound routes are not composed in this image.
// uses-cert: stamp GOLD C868-1AB1-2A2D-4C3E
net_shell::AudioApiEndpoints audioRoutesOf(ApiSide& api)
{
    boot::IEndpoint& none = api.notComposed.plain;
    return net_shell::AudioApiEndpoints{
        .profile = api.play.profile,
        .enhancement = {none, none, none, none},
        .dsp = dspRoutesOf(api),
        .presets = {none, none, none, none, none},
        .espI2s = {none, none, none},
        .bluetooth = bluetoothRoutesOf(api.play.bluetooth),
        .mixer = api.play.mixer};
}

/// The version, the Wi-Fi routes, the safe image, the battery declaration and
/// reading, and the pages; standby is not composed in this image.
// uses-cert: stamp GOLD 91BE-6886-6B2C-0294
net_shell::SystemApiEndpoints systemRoutesOf(ApiSide& api)
{
    boot::IEndpoint& none = api.notComposed.plain;
    SystemRoutes& system = api.board.system;
    PageRoutes& pages = system.pages;
    return net_shell::SystemApiEndpoints{
        .wifiProvision = system.wifi.provision,
        .wifiReset = system.wifi.reset,
        .safe = system.safe,
        .power = none,
        .battery = {api.board.battery.declaration.yes(),
                    api.board.battery.declaration.no(),
                    api.board.battery.endpoint},
        .version = system.version.endpoint,
        .pages = {pages.root, pages.update, pages.setup}};
}

/// The routes of the application API: diagnostics, analog, tuner, audio
/// profile, saved stations and system are composed; the long ones are in
/// longPartsOf().
// uses-cert: stamp GOLD B268-CDB1-C464-DF13
net_shell::ApiEndpoints routesOf(ApiSide& api)
{
    boot::IEndpoint& none = api.notComposed.plain;
    return net_shell::ApiEndpoints{
        .tuner = tunerRoutesOf(api),
        .audio = audioRoutesOf(api),
        .stations = {api.play.stations.list, api.play.stations.remove,
                     api.play.stations.reorder, api.play.stations.reset,
                     api.play.stations.recall.tune},
        .diag = api.board.diag.endpoint,
        .analog = {api.analog.on, api.analog.off, api.analog.autoOn,
                   api.analog.autoOff},
        .system = systemRoutesOf(api),
        .timer = {none, none, none, none}};
}

/// The long routes: the Wi-Fi scan, the seek, the station search and the
/// Bluetooth ones are composed, the others are refused as not composed.
// uses-cert: stamp GOLD 67C2-7CA7-6C4A-E7B2
net_shell::LongApiParts longPartsOf(ApiSide& api)
{
    api::ILongEndpoint& none = api.notComposed.longRoute;
    BtLongRoutes& bt = api.play.bluetooth.slow;
    return net_shell::LongApiParts{
        .worker = api.longWork.worker,
        .deferring = api.longWork.deferring,
        .wifiScan = api.board.system.wifi.scan,
        .radio = {api.play.radio.seek, api.play.radio.stationScan,
                  api.play.radio.bandScan, none, none},
        .bluetooth = {bt.enable, bt.disable, bt.scan, bt.connect,
                      bt.reconnect}};
}

}  // namespace

/// Power on and off go to the control; the automatic power-on to the
/// stored preference.
// uses-cert: stamp GOLD DBA7-090E-A799-106B
AnalogRoutes::AnalogRoutes(const api::AnalogPowerPorts& power,
                           const api::AnalogAutoPorts& automatic) noexcept
    : on(power, api::AnalogSwitch::On),
      off(power, api::AnalogSwitch::Off),
      autoOn(automatic, api::AnalogSwitch::On),
      autoOff(automatic, api::AnalogSwitch::Off)
{
}

/// The worker beats nowhere: it waits for work and stops with the board.
// uses-cert: stamp GOLD 72F8-696D-05A0-0BB9
LongSide::LongSide(boot_shell::IEspTaskApi& tasks,
                   const boot::IRunCondition& run) noexcept
    : worker(tasks, signal, run)
{
}

/// The diagnostics read the self-test, the peripherals and the identity.
// uses-cert: stamp GOLD 36CC-6B05-8C52-5FC2
DiagRoute::DiagRoute(const ServicesParts& parts,
                     const api::ICommandGate& gate)
    : source(composition::DiagSources{parts.diagnostics.checks,
                                      parts.diagnostics.peripherals,
                                      parts.identity}),
      endpoint(source, gate)
{
}

/// The diagnostics, system and battery routes share the command gate.
// uses-cert: stamp GOLD 40E6-FCCF-5C6A-DA80
BoardRoutes::BoardRoutes(const ServicesParts& parts,
                         const SystemSources& start,
                         const api::ICommandGate& gate, PowerStores& power)
    : diag(parts, gate), system(parts, start, gate),
      battery(api::BatteryDeclarationPorts{power.dispatcher, power.fitment,
                                           parts.platform.charge.charger,
                                           gate},
              power.status)
{
}

/// The routes read the diagnostics and the analog side; the server takes
/// every route, the long ones through the worker.
// uses-cert: stamp GOLD FED4-6A10-877E-A5A0
ApiSide::ApiSide(const ServicesParts& parts, PowerStores& power,
                 const PlayPorts& ports, const ApiStart& start)
    : board(parts, start.system, gate, power),
      analog(api::AnalogPowerPorts{power.dispatcher, power.side.control(),
                                   parts.link.clock, gate},
             api::AnalogAutoPorts{power.dispatcher, power.preference, gate}),
      play(ports, gate),
      longWork(start.longWork),
      server(parts.http, routesOf(*this), longPartsOf(*this))
{
}

}  // namespace firmware
