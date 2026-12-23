// uses-cert: stamp-file GOLD 58FA-D317-507C-27DF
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

/// The DSP routes, not composed in this image.
// uses-cert: stamp GOLD 4674-E4F4-C8EA-E972
net_shell::DspApiEndpoints dspRoutesOf(boot::IEndpoint& none)
{
    return net_shell::DspApiEndpoints{.levels = none,
                                      .vu = none,
                                      .params = none,
                                      .features = none,
                                      .bridgeOn = none,
                                      .bridgeOff = none,
                                      .eeprom = none};
}

/// The Bluetooth routes, not composed in this image.
// uses-cert: stamp GOLD 1130-6FB6-13D5-BFA0
net_shell::BluetoothApiEndpoints bluetoothRoutesOf(boot::IEndpoint& none)
{
    return net_shell::BluetoothApiEndpoints{
        .status = none,
        .paired = none,
        .codec = none,
        .speaker = none,
        .commands = {.pair = none,
                     .pairStop = none,
                     .disconnect = none,
                     .autoReconnect = none}};
}

/// The audio profile over the DSP; the other sound routes are not composed
/// in this image.
// uses-cert: stamp GOLD FE63-8704-C2C7-0705
net_shell::AudioApiEndpoints audioRoutesOf(ApiSide& api)
{
    boot::IEndpoint& none = api.notComposed.plain;
    return net_shell::AudioApiEndpoints{
        .profile = api.play.profile,
        .enhancement = {none, none, none, none},
        .dsp = dspRoutesOf(none),
        .presets = {none, none, none, none, none},
        .espI2s = {none, none, none},
        .bluetooth = bluetoothRoutesOf(none)};
}

/// The version, the Wi-Fi routes, the safe image and the pages; standby and
/// battery are not composed in this image.
// uses-cert: stamp GOLD 7DBA-12B6-04A4-9C42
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
        .battery = {none, none},
        .version = system.version.endpoint,
        .pages = {pages.root, pages.update, pages.setup}};
}

/// The routes of the application API: diagnostics, analog, tuner, audio
/// profile, saved stations and system are composed; the long ones are in
/// longPartsOf().
// uses-cert: stamp GOLD 7E92-4215-4757-BDD0
net_shell::ApiEndpoints routesOf(ApiSide& api)
{
    boot::IEndpoint& none = api.notComposed.plain;
    return net_shell::ApiEndpoints{
        .tuner = tunerRoutesOf(api),
        .audio = audioRoutesOf(api),
        .stations = {api.play.stations.list, api.play.stations.remove,
                     api.play.stations.reorder, api.play.stations.reset,
                     none},
        .diag = api.board.diag.endpoint,
        .analog = {api.analog.on, api.analog.off, api.analog.autoOn,
                   api.analog.autoOff},
        .system = systemRoutesOf(api),
        .timer = {none, none, none, none}};
}

/// The long routes: the Wi-Fi scan, the seek and the station search are
/// composed, the others are refused as not composed in this image.
// uses-cert: stamp GOLD 00AC-316C-F737-1C8B
net_shell::LongApiParts longPartsOf(ApiSide& api)
{
    api::ILongEndpoint& none = api.notComposed.longRoute;
    return net_shell::LongApiParts{
        .worker = api.longWork.worker,
        .deferring = api.longWork.deferring,
        .wifiScan = api.board.system.wifi.scan,
        .radio = {api.play.radio.seek, api.play.radio.stationScan, none,
                  none, none},
        .bluetooth = {none, none, none, none, none}};
}

}  // namespace

/// Power on and off go to the control; the automatic power-on to the
/// stored preference.
// uses-cert: stamp GOLD 7C0D-E8BA-8DB0-B2B9
AnalogRoutes::AnalogRoutes(const api::AnalogPowerPorts& power,
                           const api::AnalogAutoPorts& automatic) noexcept
    : on(power, api::AnalogSwitch::On),
      off(power, api::AnalogSwitch::Off),
      autoOn(automatic, api::AnalogSwitch::On),
      autoOff(automatic, api::AnalogSwitch::Off)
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
// uses-cert: stamp GOLD A4FB-159B-D68A-8EFC
DiagRoute::DiagRoute(const ServicesParts& parts,
                     const api::ICommandGate& gate, const FsSide& fs)
    : source(composition::DiagSources{parts.diagnostics.checks,
                                      parts.diagnostics.peripherals,
                                      parts.identity}),
      report(source, fs),
      endpoint(report, gate)
{
}

/// The diagnostics and the system routes share the command gate.
// uses-cert: stamp GOLD 52D0-5E4A-5D40-095E
BoardRoutes::BoardRoutes(const ServicesParts& parts,
                         const ApiSources& sources,
                         const api::ICommandGate& gate)
    : diag(parts, gate, sources.fs), system(parts, sources.system, gate)
{
}

/// The routes read the diagnostics and the analog side; the server takes
/// every route, the long ones through the worker.
// uses-cert: stamp GOLD C4AE-2D00-D42B-F1E8
ApiSide::ApiSide(const ServicesParts& parts, PowerStores& power,
                 const PlayPorts& ports, const ApiSources& sources)
    : board(parts, sources, gate),
      analog(api::AnalogPowerPorts{power.dispatcher, power.side.control(),
                                   parts.link.clock, gate},
             api::AnalogAutoPorts{power.dispatcher, power.preference, gate}),
      play(ports, gate),
      longWork(parts.link.tasks, parts.run),
      server(parts.http, routesOf(*this), longPartsOf(*this))
{
}

}  // namespace firmware
