// uses-cert: stamp-file GOLD A651-98D7-2A8C-107B
/// @file
/// Composition of the application API: its routes, the stand-ins of the
/// parts not composed yet and the worker of the long routes.
#include "wiring.hpp"

namespace firmware {
namespace {

/// The four tuner routes over the radio; the extended radio routes are not
/// composed in this image.
// uses-cert: stamp GOLD 4573-23AF-8685-E9C5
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
// uses-cert: stamp GOLD 7E7C-3B49-A342-7BC4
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
// uses-cert: stamp GOLD 0BC4-ADD0-7C30-2821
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

/// The audio profile and the meters over the DSP and the Bluetooth output;
/// the other sound routes are not composed in this image.
// uses-cert: stamp GOLD 525B-2D7B-64BE-EF2D
net_shell::AudioApiEndpoints audioRoutesOf(ApiSide& api)
{
    boot::IEndpoint& none = api.notComposed.plain;
    return net_shell::AudioApiEndpoints{
        .profile = api.play.profile,
        .enhancement = {none, none, none, none},
        .dsp = dspRoutesOf(api),
        .presets = {none, none, none, none, none},
        .espI2s = {none, none, none},
        .bluetooth = bluetoothRoutesOf(api.play.bluetooth)};
}

/// The version, the Wi-Fi routes, the safe image, the battery declaration and
/// reading, and the pages; standby is not composed in this image.
// uses-cert: stamp GOLD 4409-5DF2-B4FA-A71B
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
// uses-cert: stamp GOLD D015-0EF0-2FC2-1C4E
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
                   api.analog.autoOff, api.analog.stop},
        .system = systemRoutesOf(api),
        .timer = {none, none, none, none}};
}

/// The long routes: the Wi-Fi scan, the seek, the station search and the
/// Bluetooth ones are composed, the others are refused as not composed.
// uses-cert: stamp GOLD 878F-D667-1BD5-9823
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

/// Power on goes to the control, power off to the ordered stop, the
/// automatic power-on to the stored preference.
// uses-cert: stamp GOLD 7D92-4C7F-7B77-BBE4
AnalogRoutes::AnalogRoutes(const api::AnalogPowerPorts& power,
                           const api::AnalogAutoPorts& automatic,
                           const api::ListenStopPorts& stopping) noexcept
    : on(power, api::AnalogSwitch::On),
      off(stopping),
      autoOn(automatic, api::AnalogSwitch::On),
      autoOff(automatic, api::AnalogSwitch::Off),
      stop(stopping)
{
}

/// The worker beats nowhere: it waits for work and stops with the board.
// uses-cert: stamp GOLD 5A6D-A247-0C2F-6C1B
LongSide::LongSide(boot_shell::IEspTaskApi& tasks,
                   const boot::IRunCondition& run) noexcept
    : worker(tasks, signal, run)
{
}

/// The diagnostics read the self-test, the peripherals and the identity.
// uses-cert: stamp GOLD 4519-7318-F529-0DA8
DiagRoute::DiagRoute(const ServicesParts& parts,
                     const api::ICommandGate& gate)
    : source(composition::DiagSources{parts.diagnostics.checks,
                                      parts.diagnostics.peripherals,
                                      parts.identity}),
      endpoint(source, gate)
{
}

/// The diagnostics, system and battery routes share the command gate.
// uses-cert: stamp GOLD 2CEF-819F-E2B9-C433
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
// uses-cert: stamp GOLD 373D-D9E7-5EAF-20FA
ApiSide::ApiSide(const ServicesParts& parts, PowerStores& power,
                 const PlayPorts& ports, const ApiStart& start)
    : board(parts, start.system, gate, power),
      analog(api::AnalogPowerPorts{power.dispatcher, power.side.control(),
                                   parts.link.clock, gate},
             api::AnalogAutoPorts{power.dispatcher, power.preference, gate},
             api::ListenStopPorts{ports.listen.stop, parts.link.clock, gate}),
      play(ports, gate),
      longWork(start.longWork),
      server(parts.http, routesOf(*this), longPartsOf(*this))
{
}

}  // namespace firmware
