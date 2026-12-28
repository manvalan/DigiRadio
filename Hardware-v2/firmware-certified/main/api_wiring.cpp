// uses-cert: stamp-file GOLD EDF3-1D1C-83F8-131A
/// @file
/// Composition of the application API: its routes, the stand-ins of the
/// parts not composed yet and the worker of the long routes.
#include "wiring.hpp"

namespace firmware {
namespace {

/// The four tuner routes over the radio, the signal, the antenna curve and
/// the crystal job; the other extended radio routes are not composed in
/// this image.
// uses-cert: stamp GOLD 23ED-A816-10C3-AD8D
net_shell::TunerApiEndpoints tunerRoutesOf(ApiSide& api)
{
    boot::IEndpoint& none = api.notComposed.plain;
    return net_shell::TunerApiEndpoints{
        .status = api.play.tuner.status,
        .services = api.play.tuner.services,
        .tune = api.play.tuner.tune,
        .play = api.play.tuner.play,
        .radio = {.follow = none,
                  .signal = api.play.radio.signal,
                  .spectrum = none,
                  .slide = {api.notComposed.slide, api.gate},
                  .antenna = none,
                  .curve = {api.play.radio.curve.job,
                            api.play.radio.curve.cancel,
                            api.play.radio.curve.apply,
                            api.play.radio.curve.factory},
                  .crystal = {api.play.radio.crystal.job,
                              api.play.radio.crystal.cancel,
                              api.play.radio.crystal.factory}}};
}

/// The DSP routes: the reads of the meters; the others are not composed in
/// this image.
// uses-cert: stamp GOLD 23B3-95BC-ECA0-F7F4
net_shell::DspApiEndpoints dspRoutesOf(ApiSide& api)
{
    boot::IEndpoint& none = api.notComposed.plain;
    return net_shell::DspApiEndpoints{.levels = api.play.sound.meters.levels,
                                      .vu = api.play.sound.meters.vu,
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
// uses-cert: stamp GOLD 2230-DD28-030C-5DCC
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
        .mixing = {api.play.sound.mixer, api.play.sound.scenes,
                   api.play.sound.equalizer, api.play.sound.speaker,
                   api.play.sound.toslink, api.play.sound.esp32}};
}

/// The version, the Wi-Fi routes, the safe image, the battery declaration and
/// reading, and the pages; standby is not composed in this image.
// uses-cert: stamp GOLD 6AF1-C938-BB5B-BE5F
net_shell::SystemApiEndpoints systemRoutesOf(ApiSide& api)
{
    boot::IEndpoint& none = api.notComposed.plain;
    SystemRoutes& system = api.board.system;
    PageRoutes& pages = system.pages;
    return net_shell::SystemApiEndpoints{
        .wifi = {system.wifi.provision, system.wifi.reset},
        .safe = system.safe,
        .power = none,
        .battery = {api.board.battery.declaration.yes(),
                    api.board.battery.declaration.no(),
                    api.board.battery.endpoint,
                    api.board.electrical.endpoint},
        .version = system.version.endpoint,
        .fsFormat = api.board.fsFormat,
        .pages = {pages.root, pages.update, pages.setup}};
}

/// The routes of the application API: diagnostics, analog, tuner, audio
/// profile, saved stations, system and the sleep timer are composed; the
/// long ones are in longPartsOf().
// uses-cert: stamp GOLD 0211-81A6-97B1-328F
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
                   api.analog.autoOff, api.analog.off},
        .system = systemRoutesOf(api),
        .timer = {api.play.sleep, none, none, none}};
}

/// The long routes: the Wi-Fi scan, the seek, the station search, the band
/// scan, xtal-calibrate and the Bluetooth ones are composed; xtal-measure,
/// which the crystal job replaces, is refused as not composed.
// uses-cert: stamp GOLD 51C8-3C5A-6634-F62D
net_shell::LongApiParts longPartsOf(ApiSide& api)
{
    api::ILongEndpoint& none = api.notComposed.longRoute;
    BtLongRoutes& bt = api.play.bluetooth.slow;
    return net_shell::LongApiParts{
        .worker = api.longWork.worker,
        .deferring = api.longWork.deferring,
        .wifiScan = api.board.system.wifi.scan,
        .radio = {api.play.radio.seek, api.play.radio.stationScan,
                  api.play.radio.bandScan, none,
                  api.play.radio.xtalCalibrate},
        .bluetooth = {bt.enable, bt.disable, bt.scan, bt.connect,
                      bt.reconnect}};
}

}  // namespace

/// Power on goes to the control, power off to the ordered stop, the
/// automatic power-on to the stored preference.
// uses-cert: stamp GOLD 77D7-C4D9-A194-70A9
AnalogRoutes::AnalogRoutes(const api::AnalogPowerPorts& power,
                           const api::AnalogAutoPorts& automatic,
                           const api::ListenStopPorts& stopping) noexcept
    : on(power, api::AnalogSwitch::On),
      off(stopping),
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
// uses-cert: stamp GOLD 53A6-6AF3-4207-9762
DiagRoute::DiagRoute(const ServicesParts& parts,
                     const api::ICommandGate& gate, const FsSide& fs)
    : source(composition::DiagSources{parts.diagnostics.checks,
                                      parts.diagnostics.peripherals,
                                      parts.identity}),
      report(source, fs),
      endpoint(report, gate)
{
}

/// The diagnostics, system and battery routes share the command gate.
// uses-cert: stamp GOLD 2D19-71CD-C236-023F
BoardRoutes::BoardRoutes(const ServicesParts& parts, const ApiStart& start,
                         const api::ICommandGate& gate, const BoardPower& power)
    : diag(parts, gate, start.fs), system(parts, start.system, gate),
      battery(api::BatteryDeclarationPorts{power.stores.dispatcher,
                                           power.stores.fitment,
                                           parts.platform.charge.charger,
                                           gate},
              power.stores.status),
      electrical(power.loads, power.stores.status, gate),
      fsFormat(start.fsFormat, gate, power.stores.dispatcher)
{
}

/// The routes read the diagnostics and the analog side; the server takes
/// every route, the long ones through the worker.
// uses-cert: stamp GOLD 2F2B-78C4-96C7-B477
ApiSide::ApiSide(const ServicesParts& parts, PowerStores& power,
                 const PlayPorts& ports, const ApiStart& start)
    : board(parts, start, gate,
            {power, {start.analog, ports.listen.view, parts.link.clock}}),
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
